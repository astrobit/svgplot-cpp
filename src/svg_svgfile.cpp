#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cfloat>
#include <ctime>
#include <cstdint>
#include <svg_plot.h>
#include <sstream>

using namespace svgplot;

///////////////////////////////////////////////////////////////////////////////
//
// SVG output
//
// The interface follows the PostScript drawing model: there is a current path,
// color, line width, dash pattern, origin, and clipping region, and the origin
// is at the bottom left of the page with y increasing upward.  SVG has no
// current path or graphics state, and y increases downward, so
//	- the graphics state is tracked here (m_vState) and written out as
//	  attributes of each element at the time that it is drawn.
//	- coordinates are converted to absolute page positions as they are
//	  received (see Page_X, Page_Y).
// One SVG user unit is one point (1/72 inch).
//
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
//
// Local helper functions
//
///////////////////////////////////////////////////////////////////////////////

// number of bytes in the UTF-8 sequence starting at i_tPos, or 0 if it is not valid UTF-8
static size_t UTF8_Length(const std::string & i_szText, size_t i_tPos)
{
	unsigned char ucLead = i_szText[i_tPos];
	size_t tLen = 0;
	if (ucLead < 0x80)
		tLen = 1;
	else if (ucLead >= 0xC2 && ucLead <= 0xDF)
		tLen = 2;
	else if (ucLead >= 0xE0 && ucLead <= 0xEF)
		tLen = 3;
	else if (ucLead >= 0xF0 && ucLead <= 0xF4)
		tLen = 4;
	if (i_tPos + tLen > i_szText.size())
		tLen = 0;
	for (size_t tI = 1; tI < tLen; tI++)
	{
		if ((i_szText[i_tPos + tI] & 0xC0) != 0x80)
			return 0;
	}
	if (tLen >= 3)
	{ // overlong sequences, surrogates, and values beyond U+10FFFF are not allowed
		unsigned char ucNext = i_szText[i_tPos + 1];
		if ((ucLead == 0xE0 && ucNext < 0xA0) || (ucLead == 0xED && ucNext > 0x9F) ||
			(ucLead == 0xF0 && ucNext < 0x90) || (ucLead == 0xF4 && ucNext > 0x8F))
			tLen = 0;
	}
	return tLen;
}

static std::string Char_Reference(unsigned int i_uiCode_Point)
{
	char lpszRef[16];
	snprintf(lpszRef,sizeof(lpszRef),"&#%u;",i_uiCode_Point);
	return lpszRef;
}

// Make text safe to place in the file. UTF-8 text is retained; any byte that isn't valid UTF-8 is
// assumed to be Latin-1, since a single invalid byte would make the entire file unreadable
static std::string Escape_XML(const std::string & i_szText)
{
	std::string szRet;
	size_t tI = 0;
	while (tI < i_szText.size())
	{
		unsigned char ucCurr = i_szText[tI];
		size_t tLen = UTF8_Length(i_szText,tI);
		if (tLen == 0)
		{
			szRet += Char_Reference(ucCurr);
			tLen = 1;
		}
		else if (ucCurr == '&')
			szRet += "&amp;";
		else if (ucCurr == '<')
			szRet += "&lt;";
		else if (ucCurr == '>')
			szRet += "&gt;";
		else if (ucCurr < 0x20 || ucCurr == 0x7F) // control characters aren't allowed
			szRet += ' ';
		else
			szRet.append(i_szText,tI,tLen);
		tI += tLen;
	}
	return szRet;
}

// convert text that uses the encoding of the PostScript Symbol font (e.g. 'a' is alpha) to unicode
static std::string Symbol_Font_To_XML(const std::string & i_szText)
{
	static const unsigned int uiUpper[26] = {
		0x0391,0x0392,0x03A7,0x0394,0x0395,0x03A6,0x0393,0x0397,0x0399,0x03D1,0x039A,0x039B,0x039C,
		0x039D,0x039F,0x03A0,0x0398,0x03A1,0x03A3,0x03A4,0x03A5,0x03C2,0x03A9,0x039E,0x03A8,0x0396};
	static const unsigned int uiLower[26] = {
		0x03B1,0x03B2,0x03C7,0x03B4,0x03B5,0x03C6,0x03B3,0x03B7,0x03B9,0x03D5,0x03BA,0x03BB,0x03BC,
		0x03BD,0x03BF,0x03C0,0x03B8,0x03C1,0x03C3,0x03C4,0x03C5,0x03D6,0x03C9,0x03BE,0x03C8,0x03B6};
	std::string szRet;
	std::string szOther; // keep other characters together so that multibyte characters aren't split
	for (size_t tI = 0; tI < i_szText.size(); tI++)
	{
		char chCurr = i_szText[tI];
		bool bUpper = (chCurr >= 'A' && chCurr <= 'Z');
		bool bLower = (chCurr >= 'a' && chCurr <= 'z');
		if (bUpper || bLower)
		{
			szRet += Escape_XML(szOther);
			szOther.clear();
			szRet += Char_Reference(bUpper ? uiUpper[chCurr - 'A'] : uiLower[chCurr - 'a']);
		}
		else
			szOther += chCurr;
	}
	return szRet + Escape_XML(szOther);
}

static std::string Color_String(const color_triplet & i_cColor)
{
	const double dComponents[3] = {i_cColor.m_dRed, i_cColor.m_dGreen, i_cColor.m_dBlue};
	int iComponents[3];
	for (unsigned int uiI = 0; uiI < 3; uiI++)
	{
		double dValue = dComponents[uiI];
		if (!(dValue > 0.0)) // also catches nan
			dValue = 0.0;
		else if (dValue > 1.0)
			dValue = 1.0;
		iComponents[uiI] = (int)(dValue * 255.0 + 0.5);
	}
	char lpszColor[40];
	snprintf(lpszColor,sizeof(lpszColor),"#%02x%02x%02x",iComponents[0],iComponents[1],iComponents[2]);
	return lpszColor;
}

static const char * Font_Family(PS_FONT i_eFont)
{
	const char * lpszRet;
	switch (i_eFont)
	{
	case HELVETICA:
		lpszRet = "Helvetica, Arial, 'Liberation Sans', sans-serif";
		break;
	case COURIER:
		lpszRet = "Courier, 'Courier New', 'Liberation Mono', monospace";
		break;
	case TIMES:
	case SYMBOL: // symbols are written using unicode, so a special font isn't needed
	default:
		lpszRet = "Times, 'Times New Roman', 'Liberation Serif', serif";
		break;
	}
	return lpszRet;
}

// PostScript can measure text while drawing, but an SVG can't, so the size of the text has to be
// estimated. Horizontal justification does not depend on this; it is handled by the SVG viewer.
// Results are relative to the font size.
static double Estimate_Width(const std::string & i_szText, PS_FONT i_eFont)
{
	double dWidth = 0.0;
	for (size_t tI = 0; tI < i_szText.size(); tI++)
	{
		char chCurr = i_szText[tI];
		if ((chCurr & 0xC0) == 0x80) // UTF-8 continuation; already counted
			continue;
		if (i_eFont == COURIER)
			dWidth += 0.6;
		else if (chCurr != 0 && strchr(" .,;:!'|/()[]-ijltfrI",chCurr) != nullptr)
			dWidth += 0.3;
		else if (chCurr != 0 && strchr("mwMW%@",chCurr) != nullptr)
			dWidth += 0.85;
		else if (chCurr >= 'A' && chCurr <= 'Z')
			dWidth += 0.67;
		else
			dWidth += 0.5;
	}
	return dWidth;
}

static void Estimate_Height(const std::string & i_szText, PS_FONT i_eFont, double & io_dAscent, double & io_dDescent)
{
	double dTall = 0.676, dShort = 0.46, dDescent = 0.217; // Times
	if (i_eFont == HELVETICA)
	{
		dTall = 0.718;
		dShort = 0.538;
		dDescent = 0.214;
	}
	else if (i_eFont == COURIER)
	{
		dTall = 0.622;
		dShort = 0.441;
		dDescent = 0.157;
	}
	for (size_t tI = 0; tI < i_szText.size(); tI++)
	{
		char chCurr = i_szText[tI];
		if (chCurr == ' ' || chCurr == 0)
			continue;
		double dAscent = strchr("acegmnopqrsuvwxyz.,-_:;+=~",chCurr) != nullptr ? dShort : dTall;
		if (dAscent > io_dAscent)
			io_dAscent = dAscent;
		if (strchr("gjpqy()[]{}|,;",chCurr) != nullptr && dDescent > io_dDescent)
			io_dDescent = dDescent;
	}
}

///////////////////////////////////////////////////////////////////////////////
//
// PNG encoding, used to embed images
//
///////////////////////////////////////////////////////////////////////////////

static void Append_U32(std::string & io_szData, uint32_t i_uiValue)
{
	for (int iShift = 24; iShift >= 0; iShift -= 8)
		io_szData += (char)((i_uiValue >> iShift) & 0xFF);
}

static void Append_PNG_Chunk(std::string & io_szPNG, const char * i_lpszType, const std::string & i_szData)
{
	std::string szBody = i_lpszType + i_szData;
	uint32_t uiCRC = 0xFFFFFFFF;
	for (size_t tI = 0; tI < szBody.size(); tI++)
	{
		uiCRC ^= (unsigned char)szBody[tI];
		for (unsigned int uiBit = 0; uiBit < 8; uiBit++)
			uiCRC = (uiCRC & 1) ? (uiCRC >> 1) ^ 0xEDB88320 : (uiCRC >> 1);
	}
	Append_U32(io_szPNG,i_szData.size());
	io_szPNG += szBody;
	Append_U32(io_szPNG,~uiCRC);
}

// i_szScanlines contains, for each row, a filter byte (0) followed by the 8-bit RGB values.
// The data are not compressed so that there is no need for an external library (e.g. zlib)
static std::string Encode_PNG(const std::string & i_szScanlines, size_t i_tWidth, size_t i_tHeight)
{
	const size_t tMax_Block = 65535;
	std::string szZlib("\x78\x01",2);
	uint32_t uiA = 1, uiB = 0; // Adler-32 checksum
	for (size_t tPos = 0; tPos < i_szScanlines.size(); tPos += tMax_Block)
	{
		size_t tLen = i_szScanlines.size() - tPos;
		bool bLast = (tLen <= tMax_Block);
		if (!bLast)
			tLen = tMax_Block;
		szZlib += (char)(bLast ? 1 : 0);
		szZlib += (char)(tLen & 0xFF);
		szZlib += (char)(tLen >> 8);
		szZlib += (char)(~tLen & 0xFF);
		szZlib += (char)((~tLen >> 8) & 0xFF);
		szZlib.append(i_szScanlines,tPos,tLen);
		for (size_t tI = tPos; tI < tPos + tLen; tI++)
		{
			uiA = (uiA + (unsigned char)i_szScanlines[tI]) % 65521;
			uiB = (uiB + uiA) % 65521;
		}
	}
	Append_U32(szZlib,(uiB << 16) | uiA);

	std::string szHeader;
	Append_U32(szHeader,i_tWidth);
	Append_U32(szHeader,i_tHeight);
	szHeader += std::string("\x08\x02\x00\x00\x00",5); // 8 bits per channel, RGB

	std::string szPNG("\x89PNG\r\n\x1a\n",8);
	Append_PNG_Chunk(szPNG,"IHDR",szHeader);
	Append_PNG_Chunk(szPNG,"IDAT",szZlib);
	Append_PNG_Chunk(szPNG,"IEND","");
	return szPNG;
}

static std::string Encode_Base64(const std::string & i_szData)
{
	static const char lpszDigits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	std::string szRet;
	szRet.reserve((i_szData.size() + 2) / 3 * 4);
	for (size_t tI = 0; tI < i_szData.size(); tI += 3)
	{
		size_t tRemain = i_szData.size() - tI;
		uint32_t uiValue = (uint32_t)(unsigned char)i_szData[tI] << 16;
		if (tRemain > 1)
			uiValue |= (uint32_t)(unsigned char)i_szData[tI + 1] << 8;
		if (tRemain > 2)
			uiValue |= (unsigned char)i_szData[tI + 2];
		szRet += lpszDigits[(uiValue >> 18) & 0x3F];
		szRet += lpszDigits[(uiValue >> 12) & 0x3F];
		szRet += tRemain > 1 ? lpszDigits[(uiValue >> 6) & 0x3F] : '=';
		szRet += tRemain > 2 ? lpszDigits[uiValue & 0x3F] : '=';
	}
	return szRet;
}

///////////////////////////////////////////////////////////////////////////////
//
// svgfile class members
//
///////////////////////////////////////////////////////////////////////////////

svgfile::svgfile(const char * i_lpszFormat)
{
	snprintf(m_lpszFormat,sizeof(m_lpszFormat),"%s",i_lpszFormat);
	m_lpFileOut = NULL;
	m_lpszFilename = NULL;
	m_dPage_Height = 0.0;
	m_uiNum_Clips = 0;
	m_vState.push_back(graphics_state());

	// generate symbol mapping from symbols the user will use to unicode
	m_mSymbol_Map["Ang"] = "&#x00C5;";
	m_mSymbol_Map["Aring"] = "&#x00C5;";
	m_mSymbol_Map["Alpha"] = "&#x0391;";
	m_mSymbol_Map["Beta"] = "&#x0392;";
	m_mSymbol_Map["Gamma"] = "&#x0393;";
	m_mSymbol_Map["Delta"] = "&#x0394;";
	m_mSymbol_Map["Epsilon"] = "&#x0395;";
	m_mSymbol_Map["Zeta"] = "&#x0396;";
	m_mSymbol_Map["Eta"] = "&#x0397;";
	m_mSymbol_Map["Theta"] = "&#x0398;";
	m_mSymbol_Map["Iota"] = "&#x0399;";
	m_mSymbol_Map["Kappa"] = "&#x039A;";
	m_mSymbol_Map["Lambda"] = "&#x039B;";
	m_mSymbol_Map["Mu"] = "&#x039C;";
	m_mSymbol_Map["Nu"] = "&#x039D;";
	m_mSymbol_Map["Xi"] = "&#x039E;";
	m_mSymbol_Map["Omicron"] = "&#x039F;";
	m_mSymbol_Map["Pi"] = "&#x03A0;";
	m_mSymbol_Map["Rho"] = "&#x03A1;";
	m_mSymbol_Map["Sigma"] = "&#x03A3;";
	m_mSymbol_Map["Tau"] = "&#x03A4;";
	m_mSymbol_Map["Upsilon"] = "&#x03A5;";
	m_mSymbol_Map["Phi"] = "&#x03A6;";
	m_mSymbol_Map["Chi"] = "&#x03A7;";
	m_mSymbol_Map["Psi"] = "&#x03A8;";
	m_mSymbol_Map["Omega"] = "&#x03A9;";
	m_mSymbol_Map["alpha"] = "&#x03B1;";
	m_mSymbol_Map["beta"] = "&#x03B2;";
	m_mSymbol_Map["gamma"] = "&#x03B3;";
	m_mSymbol_Map["delta"] = "&#x03B4;";
	m_mSymbol_Map["epsilon"] = "&#x03B5;";
	m_mSymbol_Map["zeta"] = "&#x03B6;";
	m_mSymbol_Map["eta"] = "&#x03B7;";
	m_mSymbol_Map["theta"] = "&#x03B8;";
	m_mSymbol_Map["iota"] = "&#x03B9;";
	m_mSymbol_Map["kappa"] = "&#x03BA;";
	m_mSymbol_Map["lambda"] = "&#x03BB;";
	m_mSymbol_Map["mu"] = "&#x03BC;";
	m_mSymbol_Map["nu"] = "&#x03BD;";
	m_mSymbol_Map["xi"] = "&#x03BE;";
	m_mSymbol_Map["omicron"] = "&#x03BF;";
	m_mSymbol_Map["pi"] = "&#x03C0;";
	m_mSymbol_Map["rho"] = "&#x03C1;";
	m_mSymbol_Map["sigma"] = "&#x03C3;";
	m_mSymbol_Map["tau"] = "&#x03C4;";
	m_mSymbol_Map["upsilon"] = "&#x03C5;";
	m_mSymbol_Map["phi"] = "&#x03C6;";
	m_mSymbol_Map["chi"] = "&#x03C7;";
	m_mSymbol_Map["psi"] = "&#x03C8;";
	m_mSymbol_Map["omega"] = "&#x03C9;";
	m_mSymbol_Map["vartheta"] = "&#x03D1;";
	m_mSymbol_Map["varUpsilon"] = "&#x03D2;";
	m_mSymbol_Map["varpi"] = "&#x03D6;";
	m_mSymbol_Map["prod"] = "&#x220F;";
	m_mSymbol_Map["sum"] = "&#x2211;";
	m_mSymbol_Map["oplus"] = "&#x2295;";
	m_mSymbol_Map["earth"] = "&#x2295;";
}
svgfile::~svgfile(void)
{
	Close_File();
	if (m_lpszFilename)
		delete [] m_lpszFilename;
	m_lpszFilename = NULL;
}
void	svgfile::Close_File(void)
{
	if (m_lpFileOut)
	{
		// close any groups that are still open
		while (m_vState.size() > 1)
			State_Pop();
		Close_Clip_Groups();
		fprintf(m_lpFileOut,"</g>\n</svg>\n");
		fclose(m_lpFileOut);
	}
	m_lpFileOut = NULL;
}
// Note: i_bLandscape is not used. For EPS it rotated the plot by 90 degrees so that a wide plot would
// fit on a portrait page when printed. An SVG has no paper orientation, so the plot is always upright.
void svgfile::Open_File(const char * i_lpszFilename, const char * i_lpszDocument_Title, const double & i_dWidth_Inches, const double & i_dHeight_Inches,bool /*i_bLandscape*/)
{
	Close_File();
	if (m_lpszFilename)
		delete [] m_lpszFilename;
	m_lpszFilename = new char [strlen(i_lpszFilename) + 1];
	strcpy(m_lpszFilename,i_lpszFilename);

	m_dPage_Height = i_dHeight_Inches * 72.0;
	m_uiNum_Clips = 0;
	m_szPath.clear();
	m_vState.assign(1,graphics_state());

	m_lpFileOut = fopen(m_lpszFilename,"wt");
	if (m_lpFileOut == NULL)
	{
		fprintf(stderr,"svgplot: unable to open %s for writing\n",m_lpszFilename);
		return;
	}

	char lpszDate[64];
	time_t rawtime;
	time (&rawtime);
	strftime(lpszDate,sizeof(lpszDate),"%Y-%m-%d %H:%M:%S",localtime (&rawtime));

	fprintf(m_lpFileOut,"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
	fprintf(m_lpFileOut,"<svg xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\" version=\"1.1\" width=\"%.4fin\" height=\"%.4fin\" viewBox=\"0 0 %.2f %.2f\">\n",i_dWidth_Inches,i_dHeight_Inches,i_dWidth_Inches * 72.0,i_dHeight_Inches * 72.0);
	fprintf(m_lpFileOut,"<title>%s</title>\n",Escape_XML(i_lpszDocument_Title && i_lpszDocument_Title[0] != 0 ? i_lpszDocument_Title : i_lpszFilename).c_str());
	fprintf(m_lpFileOut,"<desc>Creator: B. W. Mulligan; libsvgplot (http://github.com/astrobit/snatk). Created: %s</desc>\n",lpszDate);
	// the default miter limit for PostScript is 10, but for SVG it is 4
	fprintf(m_lpFileOut,"<g fill=\"none\" stroke=\"none\" stroke-miterlimit=\"10\">\n");
}

std::string svgfile::Format_Number(const double & i_dValue) const
{
	char lpszValue[512];
	snprintf(lpszValue,sizeof(lpszValue),m_lpszFormat,i_dValue);
	return lpszValue;
}
double svgfile::Page_X(const double & i_dX) const
{
	return m_vState.back().m_dOrigin_X + i_dX;
}
double svgfile::Page_Y(const double & i_dY) const
{
	return m_dPage_Height - (m_vState.back().m_dOrigin_Y + i_dY);
}
void svgfile::Add_To_Path(char i_chCommand, const double & i_dX, const double & i_dY) const
{
	if (!m_szPath.empty())
		m_szPath += ' ';
	m_szPath += i_chCommand;
	m_szPath += Format_Number(Page_X(i_dX));
	m_szPath += ' ';
	m_szPath += Format_Number(Page_Y(i_dY));
}
void svgfile::Close_Clip_Groups(void) const
{
	for (; m_vState.back().m_uiNum_Clip_Groups > 0; m_vState.back().m_uiNum_Clip_Groups--)
		fprintf(m_lpFileOut,"</g>\n");
}

void svgfile::Text(PS_FONT i_eFont, bool i_bItalic, bool i_bBold, int i_iFont_Size, PS_HORIZONTAL_JUSTIFICATION i_eHoirzontal_Justification, PS_VERTICAL_JUSTIFICATION i_eVertical_Justification, const color_triplet & i_cColor,const double & i_dX, const double & i_dY, const char * i_lpszText, const double & i_dRotation, const double & /*i_dLine_Width*/) const
{
	if (m_lpFileOut == NULL || i_lpszText == nullptr || !std::isfinite(i_dX) || !std::isfinite(i_dY))
		return;

	// sort the text into sections, each of which is entirely normal, superscript, or subscript
	enum section_type {normal,super,sub};
	struct text_section
	{
		section_type m_eType;
		std::string m_szXML;
		double m_dWidth;
	};
	std::vector<text_section> vSections;
	double dAscent = 0.0, dDescent = 0.0;

	std::vector< text_entity > vText_Stream = Parse_String(i_lpszText);
	section_type eCurr_Type = normal;
	bool bIn_Braces = false; // the current super/subscript is enclosed in braces
	for (std::vector< text_entity >::iterator cI = vText_Stream.begin(); cI != vText_Stream.end(); cI++)
	{
		std::string szRemainder; // normal text that follows a super/subscript that isn't enclosed in braces
		text_section cSection;
		cSection.m_dWidth = 0.0;
		switch (cI->m_eType)
		{
		case text_entity::superscript:
		case text_entity::subscript:
			if (bIn_Braces)
				fprintf(stderr,"Warning: svgplot does not support nested superscripts or subscripts: %s\n",i_lpszText);
			else
				eCurr_Type = (cI->m_eType == text_entity::superscript) ? super : sub;
			continue;
		case text_entity::leftbrace:
			bIn_Braces = (eCurr_Type != normal);
			continue;
		case text_entity::rightbrace:
			bIn_Braces = false;
			eCurr_Type = normal;
			continue;
		case text_entity::text:
			{
				std::string szText = cI->m_szData;
				if (eCurr_Type != normal && !bIn_Braces)
				{ // only the first character is part of the super/subscript
					size_t tLen = UTF8_Length(szText,0);
					if (tLen == 0)
						tLen = 1;
					szRemainder = szText.substr(tLen);
					szText.resize(tLen);
				}
				cSection.m_szXML = (i_eFont == SYMBOL) ? Symbol_Font_To_XML(szText) : Escape_XML(szText);
				cSection.m_dWidth = Estimate_Width(szText,i_eFont);
				Estimate_Height(cI->m_szData,i_eFont,dAscent,dDescent);
			}
			break;
		case text_entity::symbol:
			if (m_mSymbol_Map.count(cI->m_szData) == 1)
			{
				cSection.m_szXML = m_mSymbol_Map.at(cI->m_szData);
				cSection.m_dWidth = 0.55;
				Estimate_Height("A",i_eFont,dAscent,dDescent);
			}
			else if (!cI->m_szData.empty())
				fprintf(stderr,"Warning: svgplot does not recognize the symbol \\%s\n",cI->m_szData.c_str());
			break;
		}
		cSection.m_eType = eCurr_Type;
		// merge with the previous section if possible, e.g. for symbols in the middle of normal text
		if (!vSections.empty() && vSections.back().m_eType == eCurr_Type && (eCurr_Type == normal || bIn_Braces))
		{
			vSections.back().m_szXML += cSection.m_szXML;
			vSections.back().m_dWidth += cSection.m_dWidth;
		}
		else if (!cSection.m_szXML.empty())
			vSections.push_back(cSection);

		if (!bIn_Braces)
			eCurr_Type = normal;
		if (!szRemainder.empty())
		{
			cSection.m_eType = normal;
			cSection.m_szXML = (i_eFont == SYMBOL) ? Symbol_Font_To_XML(szRemainder) : Escape_XML(szRemainder);
			cSection.m_dWidth = Estimate_Width(szRemainder,i_eFont);
			vSections.push_back(cSection);
		}
	}
	if (vSections.empty())
		return;

	// Vertical justification is computed here instead of using the dominant-baseline attribute
	// because that attribute isn't handled consistently by SVG viewers
	double dBaseline_Offset = 0.0;
	if (i_eVertical_Justification == TOP)
		dBaseline_Offset = (dAscent + dDescent) * i_iFont_Size;
	else if (i_eVertical_Justification == MIDDLE)
		dBaseline_Offset = (dAscent + dDescent) * i_iFont_Size * 0.5;

	std::string szX = Format_Number(Page_X(i_dX));
	std::string szY = Format_Number(Page_Y(i_dY));
	fprintf(m_lpFileOut,"<text x=\"%s\" y=\"%s\"",szX.c_str(),Format_Number(Page_Y(i_dY) + dBaseline_Offset).c_str());
	if (i_dRotation != 0.0) // positive rotation is counterclockwise for PostScript, but clockwise for SVG
		fprintf(m_lpFileOut," transform=\"rotate(%s %s %s)\"",Format_Number(-i_dRotation).c_str(),szX.c_str(),szY.c_str());
	fprintf(m_lpFileOut," font-family=\"%s\" font-size=\"%i\"",Font_Family(i_eFont),i_iFont_Size);
	if (i_bItalic)
		fprintf(m_lpFileOut," font-style=\"italic\"");
	if (i_bBold)
		fprintf(m_lpFileOut," font-weight=\"bold\"");
	if (i_eHoirzontal_Justification == CENTER)
		fprintf(m_lpFileOut," text-anchor=\"middle\"");
	else if (i_eHoirzontal_Justification == RIGHT)
		fprintf(m_lpFileOut," text-anchor=\"end\"");
	fprintf(m_lpFileOut," fill=\"%s\" xml:space=\"preserve\">",Color_String(i_cColor).c_str());

	const int iScript_Size = (int)(i_iFont_Size * 0.45);
	double dCurr_Shift = 0.0; // current position relative to the baseline, positive is up
	double dStack_Remainder = 0.0; // amount that the first of a stacked super/subscript pair extends beyond the second
	bool bStacked = false;
	for (size_t tI = 0; tI < vSections.size(); tI++)
	{
		const text_section & cCurr = vSections[tI];
		double dShift = 0.0;
		double dDelta_X = 0.0;
		if (cCurr.m_eType == normal)
		{
			dDelta_X = dStack_Remainder;
			bStacked = false;
			dStack_Remainder = 0.0;
		}
		else
		{
			bool bSuper = (cCurr.m_eType == super);
			dShift = i_iFont_Size * (bSuper ? 0.50 : -0.25);
			dDelta_X = i_iFont_Size * (bSuper ? 0.175 : 0.065);
			if (tI > 0 && !bStacked && vSections[tI - 1].m_eType != normal && vSections[tI - 1].m_eType != cCurr.m_eType)
			{ // superscript and subscript on the same character; place one above the other
				double dPrev_Width = vSections[tI - 1].m_dWidth * iScript_Size + i_iFont_Size * (bSuper ? 0.065 : 0.175);
				double dCurr_Width = cCurr.m_dWidth * iScript_Size + dDelta_X;
				dDelta_X -= dPrev_Width;
				if (dPrev_Width > dCurr_Width)
					dStack_Remainder = dPrev_Width - dCurr_Width;
				bStacked = true;
			}
			else
			{
				dDelta_X += dStack_Remainder;
				dStack_Remainder = 0.0;
				bStacked = false;
			}
		}
		if (cCurr.m_eType == normal && dShift == dCurr_Shift && dDelta_X == 0.0)
			fprintf(m_lpFileOut,"%s",cCurr.m_szXML.c_str());
		else
		{
			fprintf(m_lpFileOut,"<tspan");
			if (dDelta_X != 0.0)
				fprintf(m_lpFileOut," dx=\"%s\"",Format_Number(dDelta_X).c_str());
			if (dShift != dCurr_Shift)
				fprintf(m_lpFileOut," dy=\"%s\"",Format_Number(dCurr_Shift - dShift).c_str());
			if (cCurr.m_eType != normal)
				fprintf(m_lpFileOut," font-size=\"%i\"",iScript_Size);
			fprintf(m_lpFileOut,">%s</tspan>",cCurr.m_szXML.c_str());
		}
		dCurr_Shift = dShift;
	}
	fprintf(m_lpFileOut,"</text>\n");
}

void svgfile::Rect_Clip(const double & i_dX, const double & i_dY, const double & i_dWidth, const double & i_dHeight) const
{
	if (m_lpFileOut == NULL)
		return;
	m_szPath.clear(); // PostScript rectclip also clears the current path
	// Everything drawn until the matching State_Pop goes in a group that has the clipping region.
	// Nesting the groups gives the intersection of the regions, the same as for PostScript.
	m_uiNum_Clips++;
	fprintf(m_lpFileOut,"<clipPath id=\"clip%u\"><rect x=\"%s\" y=\"%s\" width=\"%s\" height=\"%s\"/></clipPath>\n",m_uiNum_Clips,
		Format_Number(Page_X(i_dWidth < 0.0 ? i_dX + i_dWidth : i_dX)).c_str(),
		Format_Number(Page_Y(i_dHeight < 0.0 ? i_dY : i_dY + i_dHeight)).c_str(),
		Format_Number(std::fabs(i_dWidth)).c_str(),Format_Number(std::fabs(i_dHeight)).c_str());
	fprintf(m_lpFileOut,"<g clip-path=\"url(#clip%u)\">\n",m_uiNum_Clips);
	m_vState.back().m_uiNum_Clip_Groups++;
}
void svgfile::Move_To(const double & i_dX, const double & i_dY) const
{
	if (std::isfinite(i_dX) && std::isfinite(i_dY))
	{
		m_szPath.clear(); // always start a new path
		Add_To_Path('M',i_dX,i_dY);
	}
}
void svgfile::Line_To(const double & i_dX, const double & i_dY) const
{
	if (std::isfinite(i_dX) && std::isfinite(i_dY))
		Add_To_Path(m_szPath.empty() ? 'M' : 'L',i_dX,i_dY);
}
void svgfile::Translate(const double & i_dX, const double & i_dY) const
{
	if (std::isfinite(i_dX) && std::isfinite(i_dY))
	{
		m_vState.back().m_dOrigin_X += i_dX;
		m_vState.back().m_dOrigin_Y += i_dY;
	}
}
void svgfile::State_Push(void) const
{
	if (m_lpFileOut == NULL)
		return;
	graphics_state cState = m_vState.back();
	cState.m_uiNum_Clip_Groups = 0; // these belong to the previous state
	m_vState.push_back(cState);
	fprintf(m_lpFileOut,"<g>\n");
}
void svgfile::State_Pop(void) const
{
	if (m_lpFileOut == NULL || m_vState.size() <= 1)
		return;
	Close_Clip_Groups();
	m_vState.pop_back();
	fprintf(m_lpFileOut,"</g>\n");
}
void svgfile::Set_Line_Width(const double &i_dLine_Width) const
{
	m_vState.back().m_dLine_Width = i_dLine_Width;
}
void svgfile::Set_RGB_Color(const color_triplet & i_cColor) const
{
	m_vState.back().m_cColor = i_cColor;
}
void svgfile::Set_RGB_Color(PS_STANDARD_COLORS i_eColor) const
{
	color_triplet cColor;
	switch (i_eColor)
	{
	case STD_BLACK:
	default:
		cColor = g_cColor_Std_Black;
		break;
	case STD_WHITE:
		cColor = g_cColor_Std_White;
		break;
	case STD_RED:
		cColor = g_cColor_Std_Red;
		break;
	case STD_GREEN:
		cColor = g_cColor_Std_Green;
		break;
	case STD_BLUE:
		cColor = g_cColor_Std_Blue;
		break;
	case STD_CYAN:
		cColor = g_cColor_Std_Cyan;
		break;
	case STD_MAGENTA:
		cColor = g_cColor_Std_Magenta;
		break;
	case STD_YELLOW:
		cColor = g_cColor_Std_Yellow;
		break;
	}
	Set_RGB_Color(cColor);
}
// Note: as with the EPS version, i_dX and i_dY are not used; the image is drawn with its lower left corner
// at the current origin. data::Plot relies on this: it translates to the corner of the graph, then passes
// that same offset as i_dX and i_dY.
// The first row of data is at the bottom of the image.
void svgfile::ColorImage(const double & /*i_dX*/, const double & /*i_dY*/, const double & i_dWidth, const double & i_dHeight, int i_iColor_Depth, const std::vector<color_triplet> & i_vctImage_Data, size_t i_nRow_Length) const
{
	if (m_lpFileOut != NULL && std::isfinite(i_dWidth) && std::isfinite(i_dHeight) && i_dWidth > 0.0 && i_dHeight > 0.0 &&
		(i_iColor_Depth == 1 || i_iColor_Depth == 2 || i_iColor_Depth == 4 || i_iColor_Depth == 8 || i_iColor_Depth == 12) &&
		i_vctImage_Data.size() != 0 && i_nRow_Length != 0 && (i_vctImage_Data.size() % i_nRow_Length) == 0)
	{
		size_t tNum_Rows = i_vctImage_Data.size() / i_nRow_Length;
		// the image is always stored with 8 bits per channel; lower color depths limit the number of distinct levels
		int iMax_Level = (1 << (i_iColor_Depth > 8 ? 8 : i_iColor_Depth)) - 1;
		std::string szScanlines;
		szScanlines.reserve(tNum_Rows * (i_nRow_Length * 3 + 1));
		for (size_t tRow = tNum_Rows; tRow-- > 0;) // the first row of a PNG is at the top
		{
			szScanlines += '\0'; // no filter
			for (size_t tCol = 0; tCol < i_nRow_Length; tCol++)
			{
				const color_triplet & cCurr = i_vctImage_Data[tRow * i_nRow_Length + tCol];
				const double dComponents[3] = {cCurr.m_dRed, cCurr.m_dGreen, cCurr.m_dBlue};
				for (unsigned int uiI = 0; uiI < 3; uiI++)
				{
					double dValue = dComponents[uiI];
					if (!(dValue > 0.0)) // also catches nan
						dValue = 0.0;
					else if (dValue > 1.0)
						dValue = 1.0;
					szScanlines += (char)((int)(dValue * iMax_Level) * 255 / iMax_Level);
				}
			}
		}
		std::string szImage = Encode_Base64(Encode_PNG(szScanlines,i_nRow_Length,tNum_Rows));
		// xlink:href is used rather than href because some programs only recognize the older form
		fprintf(m_lpFileOut,"<image x=\"%s\" y=\"%s\" width=\"%s\" height=\"%s\" preserveAspectRatio=\"none\" image-rendering=\"optimizeSpeed\" style=\"image-rendering:pixelated\" xlink:href=\"data:image/png;base64,",
			Format_Number(Page_X(0.0)).c_str(),Format_Number(Page_Y(i_dHeight)).c_str(),Format_Number(i_dWidth).c_str(),Format_Number(i_dHeight).c_str());
		fwrite(szImage.data(),1,szImage.size(),m_lpFileOut);
		fprintf(m_lpFileOut,"\"/>\n");
	}
}

void svgfile::Stroke(void) const
{
	if (m_lpFileOut != NULL && !m_szPath.empty())
	{
		const graphics_state & cState = m_vState.back();
		double dWidth = std::fabs(cState.m_dLine_Width);
		if (dWidth == 0.0)
			dWidth = 0.25; // for PostScript, 0 is the thinnest possible line, but for SVG it is invisible
		fprintf(m_lpFileOut,"<path d=\"%s\" stroke=\"%s\" stroke-width=\"%s\"",m_szPath.c_str(),Color_String(cState.m_cColor).c_str(),Format_Number(dWidth).c_str());
		if (!cState.m_szDash.empty())
		{
			fprintf(m_lpFileOut," stroke-dasharray=\"%s\"",cState.m_szDash.c_str());
			if (cState.m_dDash_Offset != 0.0)
				fprintf(m_lpFileOut," stroke-dashoffset=\"%s\"",Format_Number(cState.m_dDash_Offset).c_str());
		}
		fprintf(m_lpFileOut,"/>\n");
	}
	m_szPath.clear();
}
void svgfile::Fill(void) const
{
	if (m_lpFileOut != NULL && !m_szPath.empty())
		fprintf(m_lpFileOut,"<path d=\"%s\" fill=\"%s\"/>\n",m_szPath.c_str(),Color_String(m_vState.back().m_cColor).c_str());
	m_szPath.clear();
}
void svgfile::Close_Path(void) const
{
	if (!m_szPath.empty())
		m_szPath += " Z";
}
void svgfile::Comment(const char * i_lpszComment) const
{
	if (m_lpFileOut == NULL || i_lpszComment == nullptr)
		return;
	std::string szComment = Escape_XML(i_lpszComment);
	// "--" is not allowed within a comment
	for (size_t tPos = szComment.find("--"); tPos != std::string::npos; tPos = szComment.find("--",tPos))
		szComment.insert(tPos + 1," ");
	fprintf(m_lpFileOut,"<!-- %s -->\n",szComment.c_str());
}
void svgfile::Set_Dash(const double * i_lpdPattern, unsigned int i_uiNum_Pattern_Elements, const double & i_dSpace) const
{
	graphics_state & cState = m_vState.back();
	cState.m_szDash.clear();
	cState.m_dDash_Offset = i_dSpace;
	if (i_lpdPattern)
	{
		for (unsigned int uiI = 0; uiI < i_uiNum_Pattern_Elements; uiI++)
		{
			if (uiI != 0)
				cState.m_szDash += ' ';
			cState.m_szDash += Format_Number(i_lpdPattern[uiI]);
		}
	}
}

// Draws a filled box behind where the text would be. As with the EPS version, the box is for text that is centered
// horizontally with its baseline at i_dY, regardless of justification, and extends 10% beyond the text on each side.
// The size of the box is approximate since the size of the text has to be estimated.
void svgfile::Text_Bounding_Box(PS_FONT i_eFont, bool /*i_bItalic*/, bool /*i_bBold*/, int i_iFont_Size, PS_HORIZONTAL_JUSTIFICATION /*i_eHoirzontal_Justification*/, PS_VERTICAL_JUSTIFICATION /*i_eVertical_Justification*/, const color_triplet & i_cColor,const double & i_dX, const double & i_dY, const char * i_lpszText, const double & i_dRotation, const double & /*i_dLine_Width*/) const
{
	if (m_lpFileOut == NULL || i_lpszText == nullptr || !std::isfinite(i_dX) || !std::isfinite(i_dY))
		return;
	double dAscent = 0.0, dDescent = 0.0;
	Estimate_Height(i_lpszText,i_eFont,dAscent,dDescent);
	double dWidth = Estimate_Width(i_lpszText,i_eFont) * i_iFont_Size;
	double dHeight = (dAscent + dDescent) * i_iFont_Size;
	double dTop = dAscent * i_iFont_Size + 0.1 * dHeight;

	fprintf(m_lpFileOut,"<rect x=\"%s\" y=\"%s\" width=\"%s\" height=\"%s\" fill=\"%s\"",
		Format_Number(Page_X(i_dX) - 0.6 * dWidth).c_str(),Format_Number(Page_Y(i_dY) - dTop).c_str(),
		Format_Number(1.2 * dWidth).c_str(),Format_Number(1.2 * dHeight).c_str(),Color_String(i_cColor).c_str());
	if (i_dRotation != 0.0)
		fprintf(m_lpFileOut," transform=\"rotate(%s %s %s)\"",Format_Number(-i_dRotation).c_str(),Format_Number(Page_X(i_dX)).c_str(),Format_Number(Page_Y(i_dY)).c_str());
	fprintf(m_lpFileOut,"/>\n");
}

std::vector< text_entity > svgfile::Parse_String(const std::string & i_szString) const
{
	std::vector <text_entity> veEntities;
	std::ostringstream ossCurr_Entity;

	unsigned int uiI = 0;
	while (uiI < i_szString.size())
	{
		while (uiI < i_szString.size() && i_szString[uiI] != '^' && i_szString[uiI] != '_' && i_szString[uiI] != '\\' && i_szString[uiI] != '{' && i_szString[uiI] != '}')
		{
			ossCurr_Entity << i_szString[uiI];
			uiI++;
		}
		if (i_szString[uiI] == '^')
		{
			if (ossCurr_Entity.tellp() > 0)
			{
				text_entity cEntity;

				cEntity.m_eType = text_entity::text;
				cEntity.m_szData = ossCurr_Entity.str();
				veEntities.push_back(cEntity);
				ossCurr_Entity.str("");
				ossCurr_Entity.clear();
			}
			text_entity cEntity;

			cEntity.m_eType = text_entity::superscript;
			veEntities.push_back(cEntity);
			uiI++;
		}
		else if (i_szString[uiI] == '_')
		{
			if (ossCurr_Entity.tellp() > 0)
			{
				text_entity cEntity;

				cEntity.m_eType = text_entity::text;
				cEntity.m_szData = ossCurr_Entity.str();
				veEntities.push_back(cEntity);
				ossCurr_Entity.str("");
				ossCurr_Entity.clear();
			}
			text_entity cEntity;

			cEntity.m_eType = text_entity::subscript;
			veEntities.push_back(cEntity);
			uiI++;
		}
		else if (i_szString[uiI] == '{')
		{
			if (ossCurr_Entity.tellp() > 0)
			{
				text_entity cEntity;

				cEntity.m_eType = text_entity::text;
				cEntity.m_szData = ossCurr_Entity.str();
				veEntities.push_back(cEntity);
				ossCurr_Entity.str("");
				ossCurr_Entity.clear();
			}
			text_entity cEntity;

			cEntity.m_eType = text_entity::leftbrace;
			veEntities.push_back(cEntity);
			uiI++;
		}
		else if (i_szString[uiI] == '}')
		{
			if (ossCurr_Entity.tellp() > 0)
			{
				text_entity cEntity;

				cEntity.m_eType = text_entity::text;
				cEntity.m_szData = ossCurr_Entity.str();
				veEntities.push_back(cEntity);
				ossCurr_Entity.str("");
				ossCurr_Entity.clear();
			}
			text_entity cEntity;

			cEntity.m_eType = text_entity::rightbrace;
			veEntities.push_back(cEntity);
			uiI++;
		}
		else if (i_szString[uiI] == '\\')
		{
			uiI++;
			if (i_szString[uiI] == '^')
			{
				ossCurr_Entity << '^';
				uiI++;
			}
			else if (i_szString[uiI] == '_')
			{
				ossCurr_Entity << '_';
				uiI++;
			}
			else if (i_szString[uiI] == '{')
			{
				ossCurr_Entity << '{';
				uiI++;
			}
			else if (i_szString[uiI] == '}')
			{
				ossCurr_Entity << '}';
				uiI++;
			}
			else if (i_szString[uiI] == '\\')
			{
				ossCurr_Entity << '\\';
				uiI++;
			}
			else
			{
				if (ossCurr_Entity.tellp() > 0)
				{
					text_entity cEntity;

					cEntity.m_eType = text_entity::text;
					cEntity.m_szData = ossCurr_Entity.str();
					veEntities.push_back(cEntity);
					ossCurr_Entity.str("");
					ossCurr_Entity.clear();
				}
				while (uiI < i_szString.size() && ((i_szString[uiI] >= 'A' && i_szString[uiI] <= 'Z') || (i_szString[uiI] >= 'a' && i_szString[uiI] <= 'z')))
				{
					ossCurr_Entity << i_szString[uiI];
					uiI++;
				}
				text_entity cEntity;
				cEntity.m_eType = text_entity::symbol;
				cEntity.m_szData = ossCurr_Entity.str();
				veEntities.push_back(cEntity);
				ossCurr_Entity.str("");
				ossCurr_Entity.clear();
			}
		}
	}
	if (ossCurr_Entity.tellp() > 0)
	{
		text_entity cEntity;

		cEntity.m_eType = text_entity::text;
		cEntity.m_szData = ossCurr_Entity.str();
		veEntities.push_back(cEntity);
	}
	return veEntities;
}

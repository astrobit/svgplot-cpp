//#include <cstdlib>
//#include <cstdio>
//#include <cstring>
//#include <cmath>
//#include <cfloat>
//#include <ctime>
//#include <unistd.h>
#include <svg_plot.h>
//#include <sstream>

svgplot::color::color(void) : m_vType_Cycle(std::initializer_list<svgplot::COLOR>({svgplot::BLACK, svgplot::BLUE, svgplot::RED, svgplot::MAGENTA, svgplot::GREEN, svgplot::CYAN, svgplot::YELLOW, svgplot::GREY_75, svgplot::GREY_50, svgplot::GREY_25}))
{
	m_tCurr_Idx = 0;
}

void svgplot::color::reset(void)
{
	m_tCurr_Idx = 0;
}

std::vector<svgplot::COLOR> svgplot::color::getTypeCycle(void) const{return m_vType_Cycle;}
void svgplot::color::setTypeCycle(const std::vector<svgplot::COLOR> &i_vCycle)
{
	m_vType_Cycle = i_vCycle;
	m_tCurr_Idx = 0;
}
svgplot::COLOR svgplot::color::get(void) const {if (m_tCurr_Idx < m_vType_Cycle.size()) return m_vType_Cycle[m_tCurr_Idx]; else return BLACK;}
svgplot::color::operator svgplot::COLOR() const {return get();}
void svgplot::color::set(svgplot::COLOR i_eType)
{
	m_tCurr_Idx = -1;
	for (size_t tIdx = 0; tIdx < m_vType_Cycle.size() && m_tCurr_Idx == -1; tIdx++)
	{
		if (i_eType == m_vType_Cycle[tIdx])
			m_tCurr_Idx = tIdx;
	}
	if (m_tCurr_Idx == -1) // not found
	{
		m_tCurr_Idx = m_vType_Cycle.size();
		m_vType_Cycle.push_back(i_eType);
	}
}
svgplot::color svgplot::color::operator =(svgplot::COLOR i_eType)
{
	set(i_eType);
	return *this;
}

bool svgplot::color::operator ==(const svgplot::color & i_cRHO) const
{
	return get() == i_cRHO.get();
}
bool svgplot::color::operator ==(const svgplot::COLOR & i_eRHO) const
{
	return get() == i_eRHO;
}

svgplot::color & svgplot::color::operator++(int)
{
	m_tCurr_Idx++;
	if (m_tCurr_Idx > m_vType_Cycle.size())
		m_tCurr_Idx -= m_vType_Cycle.size();
	return *this;
}
svgplot::color & svgplot::color::operator--(int)
{
	m_tCurr_Idx--;
	if (m_tCurr_Idx > m_vType_Cycle.size()) // > is intended, because size_t is an unsigned type
		m_tCurr_Idx += m_vType_Cycle.size();
	return *this;
}
svgplot::color & svgplot::color::operator++(void)
{
	m_tCurr_Idx++;
	if (m_tCurr_Idx > m_vType_Cycle.size())
		m_tCurr_Idx -= m_vType_Cycle.size();
	return *this;
}
svgplot::color & svgplot::color::operator--(void)
{
	m_tCurr_Idx--;
	if (m_tCurr_Idx > m_vType_Cycle.size()) // > is intended, because size_t is an unsigned type
		m_tCurr_Idx += m_vType_Cycle.size();
	return *this;
}
svgplot::color & svgplot::color::operator+=(size_t i_tDelta)
{
	m_tCurr_Idx += i_tDelta;
	if (m_tCurr_Idx > m_vType_Cycle.size())
		m_tCurr_Idx -= m_vType_Cycle.size();
	return *this;
}
svgplot::color & svgplot::color::operator-=(size_t i_tDelta)
{
	m_tCurr_Idx -= i_tDelta;
	if (m_tCurr_Idx > m_vType_Cycle.size()) // > is intended, because size_t is an unsigned type
		m_tCurr_Idx += m_vType_Cycle.size();
	return *this;
}
svgplot::color svgplot::color::operator+(size_t i_tDelta) const
{
	color cRet(*this);
	return (cRet += i_tDelta);
}
svgplot::color svgplot::color::operator-(size_t i_tDelta) const
{
	color cRet(*this);
	return (cRet -= i_tDelta);
}


#include <svg_plot.h>

svgplot::stipple::stipple(void) : m_vType_Cycle(std::initializer_list<svgplot::STIPPLE>({svgplot::SOLID, svgplot::SHORT_DASH, svgplot::LONG_DASH, svgplot::LONG_SHORT_DASH, svgplot::DOTTED, svgplot::SHORT_DASH_DOTTED, svgplot::LONG_DASH_DOTTED, svgplot::LONG_SHORT_DASH_DOTTED, svgplot::LONG_LONG_DASH}))

{
	m_tCurr_Idx = 0;
}

void svgplot::stipple::reset(void)
{
	m_tCurr_Idx = 0;
}

std::vector<svgplot::STIPPLE> svgplot::stipple::getTypeCycle(void) const{return m_vType_Cycle;}
void svgplot::stipple::setTypeCycle(const std::vector<svgplot::STIPPLE> &i_vCycle)
{
	m_vType_Cycle = i_vCycle;
	m_tCurr_Idx = 0;
}
svgplot::STIPPLE svgplot::stipple::get(void) const {if (m_tCurr_Idx < m_vType_Cycle.size()) return m_vType_Cycle[m_tCurr_Idx]; else return SOLID;}
svgplot::stipple::operator svgplot::STIPPLE() const {return get();}
void svgplot::stipple::set(svgplot::STIPPLE i_eType)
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
svgplot::stipple svgplot::stipple::operator =(svgplot::STIPPLE i_eType)
{
	set(i_eType);
	return *this;
}

bool svgplot::stipple::operator ==(const svgplot::stipple & i_cRHO) const
{
	return get() == i_cRHO.get();
}
bool svgplot::stipple::operator ==(const svgplot::STIPPLE & i_eRHO) const
{
	return get() == i_eRHO;
}

svgplot::stipple & svgplot::stipple::operator++(int)
{
	m_tCurr_Idx++;
	if (m_tCurr_Idx > m_vType_Cycle.size())
		m_tCurr_Idx -= m_vType_Cycle.size();
	return *this;
}
svgplot::stipple & svgplot::stipple::operator--(int)
{
	m_tCurr_Idx--;
	if (m_tCurr_Idx > m_vType_Cycle.size()) // > is intended, because size_t is an unsigned type
		m_tCurr_Idx += m_vType_Cycle.size();
	return *this;
}
svgplot::stipple & svgplot::stipple::operator++(void)
{
	m_tCurr_Idx++;
	if (m_tCurr_Idx > m_vType_Cycle.size())
		m_tCurr_Idx -= m_vType_Cycle.size();
	return *this;
}
svgplot::stipple & svgplot::stipple::operator--(void)
{
	m_tCurr_Idx--;
	if (m_tCurr_Idx > m_vType_Cycle.size()) // > is intended, because size_t is an unsigned type
		m_tCurr_Idx += m_vType_Cycle.size();
	return *this;
}
svgplot::stipple & svgplot::stipple::operator+=(size_t i_tDelta)
{
	m_tCurr_Idx += i_tDelta;
	if (m_tCurr_Idx > m_vType_Cycle.size())
		m_tCurr_Idx -= m_vType_Cycle.size();
	return *this;
}
svgplot::stipple & svgplot::stipple::operator-=(size_t i_tDelta)
{
	m_tCurr_Idx -= i_tDelta;
	if (m_tCurr_Idx > m_vType_Cycle.size()) // > is intended, because size_t is an unsigned type
		m_tCurr_Idx += m_vType_Cycle.size();
	return *this;
}
svgplot::stipple svgplot::stipple::operator+(size_t i_tDelta) const
{
	stipple cRet(*this);
	return (cRet += i_tDelta);
}
svgplot::stipple svgplot::stipple::operator-(size_t i_tDelta) const
{
	stipple cRet(*this);
	return (cRet -= i_tDelta);
}


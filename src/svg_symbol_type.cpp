#include<svg_plot.h>

svgplot::symbol_type::symbol_type(void) : m_vType_Cycle(std::initializer_list<svgplot::SYMBOL_TYPE>({svgplot::SQUARE, svgplot::CIRCLE, svgplot::TRIANGLE_UP, svgplot::TRIANGLE_DOWN, svgplot::TRIANGLE_LEFT, svgplot::TRIANGLE_RIGHT, svgplot::DIAMOND, svgplot::TIMES_SYMB, svgplot::PLUS_SYMB, svgplot::DASH_SYMB, svgplot::ASTERISK_SYMB, svgplot::STAR4, svgplot::STAR5, svgplot::STAR6}))
{
	m_tCurr_Idx = 0;
}

void svgplot::symbol_type::reset(void)
{
	m_tCurr_Idx = 0;
}
std::vector<svgplot::SYMBOL_TYPE> svgplot::symbol_type::getTypeCycle(void) const{return m_vType_Cycle;}
void svgplot::symbol_type::setTypeCycle(const std::vector<svgplot::SYMBOL_TYPE> &i_vCycle)
{
	m_vType_Cycle = i_vCycle;
	m_tCurr_Idx = 0;
}
svgplot::SYMBOL_TYPE svgplot::symbol_type::get(void) const {if (m_tCurr_Idx < m_vType_Cycle.size()) return m_vType_Cycle[m_tCurr_Idx]; else return svgplot::SQUARE;}
svgplot::symbol_type::operator svgplot::SYMBOL_TYPE() const {return get();}
void svgplot::symbol_type::set(svgplot::SYMBOL_TYPE i_eType)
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
svgplot::symbol_type svgplot::symbol_type::operator =(svgplot::SYMBOL_TYPE i_eType)
{
	set(i_eType);
	return *this;
}

bool svgplot::symbol_type::operator ==(const svgplot::symbol_type & i_cRHO) const
{
	return get() == i_cRHO.get();
}
bool svgplot::symbol_type::operator ==(const svgplot::SYMBOL_TYPE & i_eRHO) const
{
	return get() == i_eRHO;
}

svgplot::symbol_type & svgplot::symbol_type::operator++(int)
{
	m_tCurr_Idx++;
	if (m_tCurr_Idx > m_vType_Cycle.size())
		m_tCurr_Idx -= m_vType_Cycle.size();
	return *this;
}
svgplot::symbol_type & svgplot::symbol_type::operator--(int)
{
	m_tCurr_Idx--;
	if (m_tCurr_Idx > m_vType_Cycle.size()) // > is intended, because size_t is an unsigned type
		m_tCurr_Idx += m_vType_Cycle.size();
	return *this;
}
svgplot::symbol_type & svgplot::symbol_type::operator++(void)
{
	m_tCurr_Idx++;
	if (m_tCurr_Idx > m_vType_Cycle.size())
		m_tCurr_Idx -= m_vType_Cycle.size();
	return *this;
}
svgplot::symbol_type & svgplot::symbol_type::operator--(void)
{
	m_tCurr_Idx--;
	if (m_tCurr_Idx > m_vType_Cycle.size()) // > is intended, because size_t is an unsigned type
		m_tCurr_Idx += m_vType_Cycle.size();
	return *this;
}
svgplot::symbol_type & svgplot::symbol_type::operator+=(size_t i_tDelta)
{
	m_tCurr_Idx += i_tDelta;
	if (m_tCurr_Idx > m_vType_Cycle.size())
		m_tCurr_Idx -= m_vType_Cycle.size();
	return *this;
}
svgplot::symbol_type & svgplot::symbol_type::operator-=(size_t i_tDelta)
{
	m_tCurr_Idx -= i_tDelta;
	if (m_tCurr_Idx > m_vType_Cycle.size()) // > is intended, because size_t is an unsigned type
		m_tCurr_Idx += m_vType_Cycle.size();
	return *this;
}
svgplot::symbol_type svgplot::symbol_type::operator+(size_t i_tDelta) const
{
	symbol_type cRet(*this);
	return (cRet += i_tDelta);
}
svgplot::symbol_type svgplot::symbol_type::operator-(size_t i_tDelta) const
{
	symbol_type cRet(*this);
	return (cRet -= i_tDelta);
}


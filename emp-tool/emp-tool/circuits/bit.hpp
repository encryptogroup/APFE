inline Bit::Bit(bool b, int party) {
	if (party == PUBLIC)
		bit = CircuitExecution::getCircExec()->public_label(b);
	else ProtocolExecution::getProtExec()->feed(&bit, party, &b, 1);
}

inline Bit Bit::select(const Bit & select, const Bit & new_v) const{
	Bit tmp = *this;
	tmp = tmp ^ new_v;
	tmp = tmp & select;
	return *this ^ tmp;
}

template<typename O>
inline O Bit::reveal(int party) const {
	O res;
	ProtocolExecution::getProtExec()->reveal(&res, party, &bit, 1);
	return res;
}

template<>
inline string Bit::reveal<string>(int party) const {
	bool res;
	ProtocolExecution::getProtExec()->reveal(&res, party, &bit, 1);
	return res ? "true" : "false";
}

inline Bit Bit::operator==(const Bit& rhs) const {
	return !(*this ^ rhs);
}

inline Bit Bit::operator!=(const Bit& rhs) const {
	return (*this) ^ rhs;
}

inline Bit Bit::operator &(const Bit& rhs) const{
	Bit res;
	res.bit = CircuitExecution::getCircExec()->and_gate(bit, rhs.bit);
	return res;
}
inline Bit Bit::operator ^(const Bit& rhs) const{
	Bit res;
	res.bit = CircuitExecution::getCircExec()->xor_gate(bit, rhs.bit);
	return res;
}
inline Bit Bit::operator ^=(const Bit& rhs) {
	this->bit = CircuitExecution::getCircExec()->xor_gate(bit, rhs.bit);
	return (*this);
}

inline Bit Bit::operator |(const Bit& rhs) const{
	return (*this ^ rhs) ^ (*this & rhs);
}

inline Bit Bit::operator!() const {
	return CircuitExecution::getCircExec()->not_gate(bit);
}

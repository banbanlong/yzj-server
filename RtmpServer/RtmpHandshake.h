#pragma once
#include"../EdoyunNet/BufferReader.h"
#include<random>
#include<string.h>
class RtmpHandshake
{
public:
	enum State//握手顺序
	{
		HANDSHAKE_C0C1,
		HANDSHAKE_S0S1S2,
		HANDSHAKE_C2,
		HANDSHAKE_COMPLETE
	};

	RtmpHandshake(State state);
	virtual ~RtmpHandshake();

	int Parse(BufferReader& in_buffer, char* res_buf, uint32_t res_buf_size);

	bool IsCompleted() const
	{
		return handshake_state_ == HANDSHAKE_COMPLETE;
	}
	
	int BuildC0C1(char* buf,uint32_t buf_size);

private:
	State handshake_state_;
};
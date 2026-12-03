#ifndef FLYFF_CLIENT_DEATH_FADE_H
#define FLYFF_CLIENT_DEATH_FADE_H

// Client presentation only: follow the received native death/alive state.
// No model, HP, revival request or input state is changed by this clock.
class CDeathFade
{
	unsigned int m_player;
	unsigned int m_startedAt;
	float m_fromAlpha;
	float m_alpha;
	bool m_hasPlayer;
	bool m_dead;
	int m_packetState; // -1 unknown, 0 revived, 1 killed

	void Advance( unsigned int now )
	{
		const unsigned int elapsed = now - m_startedAt;
		const float target = m_dead ? (float)MaxAlpha : 0.0f;
		const unsigned int delay = m_dead ? DeathHoldMs : 0;
		const unsigned int duration = m_dead ? DeathFadeMs : RevivalFadeMs;
		if( elapsed <= delay )
		{
			m_alpha = m_fromAlpha;
			return;
		}
		if( elapsed - delay >= duration )
		{
			m_alpha = m_fromAlpha = target;
			m_startedAt = now;
		}
		else
		{
			const float t = (float)( elapsed - delay ) / duration;
			const float blend = t * t * ( 3.0f - 2.0f * t );
			m_alpha = m_fromAlpha + ( target - m_fromAlpha ) * blend;
		}
	}

public:
	enum { DeathHoldMs = 3000, DeathFadeMs = 2000, RevivalFadeMs = 800, MaxAlpha = 191 };
	CDeathFade() { Reset(); }
	void Reset()
	{
		m_player = m_startedAt = 0;
		m_fromAlpha = m_alpha = 0.0f;
		m_hasPlayer = m_dead = false;
		m_packetState = -1;
	}
	void SetPacketState( unsigned int player, bool dead, unsigned int now )
	{
		if( !m_hasPlayer || m_player != player )
		{
			Reset(); m_hasPlayer = true; m_player = player; m_startedAt = now;
		}
		Advance( now );
		m_fromAlpha = m_alpha; m_startedAt = now;
		m_dead = dead; m_packetState = dead ? 1 : 0;
	}
	// Loading is not an alive-state observation: continue the last trajectory.
	unsigned int Sample( unsigned int now )
	{
		Advance( now );
		return (unsigned int)( m_alpha + 0.5f );
	}
	unsigned int Update( unsigned int player, bool dead, unsigned int now )
	{
		if( !m_hasPlayer || m_player != player )
		{
			Reset();
			m_hasPlayer = true;
			m_player = player;
			m_startedAt = now;
		}
		if( m_packetState >= 0 ) dead = m_packetState != 0;
		Advance( now );
		if( m_dead != dead )
		{
			m_fromAlpha = m_alpha;
			m_startedAt = now;
			m_dead = dead;
		}
		return (unsigned int)( m_alpha + 0.5f );
	}
};

#endif

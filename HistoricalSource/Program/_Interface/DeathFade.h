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

	void Advance( unsigned int now )
	{
		const unsigned int elapsed = now - m_startedAt;
		const float target = m_dead ? (float)MaxAlpha : 0.0f;
		if( elapsed >= DurationMs )
		{
			m_alpha = m_fromAlpha = target;
			m_startedAt = now;
		}
		else
		{
			const float t = (float)elapsed / DurationMs;
			const float blend = t * t * ( 3.0f - 2.0f * t );
			m_alpha = m_fromAlpha + ( target - m_fromAlpha ) * blend;
		}
	}

public:
	enum { DurationMs = 600, MaxAlpha = 230 };
	CDeathFade() { Reset(); }
	void Reset()
	{
		m_player = m_startedAt = 0;
		m_fromAlpha = m_alpha = 0.0f;
		m_hasPlayer = m_dead = false;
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

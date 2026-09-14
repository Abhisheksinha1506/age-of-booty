#pragma once

//

#include <deque>
#include "ATG\ATGFont.h"

//

class ChatPanel
{
protected:

	bool					m_open;

	std::wstring			m_outgoingText;

	struct TextLine
	{
		std::wstring		m_text;
		D3DCOLOR			m_color;
		float				m_timer;
	};

	std::deque<TextLine>	m_incomingLines;

	ATG::Font *				m_font;

	int						m_posX;
	int						m_posY;

	void AddLine( const TextLine & tl );

	static const float		m_textDuration;

public:

	ChatPanel(void);
	~ChatPanel(void);

	void Initialize( void );

	void SetPos( int x, int y, int width, int height )
	{
		m_posX = x;
		m_posY = y;
	}

	void Open( void );
	void Close( void );

	bool IsOpen( void ) const
	{
		return m_open;
	}

	void Update( void );

	void Draw( void );

	void Key( WPARAM key );
	void KeyUp( WPARAM keyCode );

	void SendPacket( void );

	void ReceiveLine( const std::wstring & text, Player * player );
	void ReceiveLine( const std::wstring & text, const std::wstring & sender );

	void AddLine( const std::wstring & text, unsigned int color );
};

//

extern ChatPanel Chat;

//

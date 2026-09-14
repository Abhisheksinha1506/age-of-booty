#include "stdafx.h"

#include "ChatPanel.h"
#include "Network\BasePacket.h"
#include "Player\Player.h"

//

ChatPanel Chat;

//

const float ChatPanel::m_textDuration = 5.0f;

//

ChatPanel::ChatPanel(void) : m_open( false )
{
}

//

ChatPanel::~ChatPanel(void)
{
}

//

void ChatPanel::Initialize( void )
{
	m_font = new ATG::Font();
	const char* fontFileName = "Fonts\\Button Plunder_12";

	m_font->Create( fontFileName );
}

//

void ChatPanel::Open( void )
{
	m_open = true;
}

//

void ChatPanel::Close( void )
{
	m_open = false;
	m_outgoingText.clear();
}

//

void ChatPanel::Update( void )
{	
	int numPops = 0;
	std::deque<TextLine>::iterator it = m_incomingLines.begin();
	for ( ; it != m_incomingLines.end(); ++it )
	{
		TextLine & tl = *it;
		tl.m_timer -= Global.GetDT();
		if ( tl.m_timer < 0.0f )
		{
			numPops++;
		}
	}

	for ( int i = 0; i < numPops; i++ )
	{
		m_incomingLines.pop_front();
	}
}

//

void ChatPanel::Draw( void )
{
// ALWAYS DRAW INCOMING LINES

	if ( !m_incomingLines.empty() )
	{		
	// draw lines.
		int x = m_posX;
		int y = m_posY;

		int dy = 4 + m_font->GetFontHeight();

		std::deque< TextLine >::const_iterator it = m_incomingLines.begin();
		for ( ; it != m_incomingLines.end(); ++it )
		{
			const TextLine & tl = *it;

		// TODO: choose contrasting background color
			float r = ( ( tl.m_color >> 16 ) & 0xff ) / 255.0f;
			float g = ( ( tl.m_color >> 8 ) & 0xff ) / 255.0f;
			float b = ( tl.m_color & 0xff ) / 255.0f;
			float grayScale = 0.3f*r + 0.59f*g + 0.11f*b;
			
			float alpha = ( tl.m_timer > 1.0f ) ? 1.0f : tl.m_timer;
			DWORD a = ((DWORD)(0x80*alpha) << 24 );
			DWORD bg = ( grayScale < 0.5f ) ? a | 0xffffff : a;

			float tw, th;
			m_font->GetTextExtent( tl.m_text.c_str(), &tw, &th );
			ATG::RenderBackground( x-4, y, tw+4, th, bg, bg );

			y += dy;
		}

		x = m_posX;
		y = m_posY;

		it = m_incomingLines.begin();
		for ( ; it != m_incomingLines.end(); ++it )
		{
			const TextLine & tl = *it;
			float alpha = ( tl.m_timer > 1.0f ) ? 1.0f : tl.m_timer;
			DWORD a = ((DWORD)(0xff*alpha) << 24 );
			DWORD color = a | ( tl.m_color & 0x00ffffff );

			m_font->DrawText( x, y, color, tl.m_text.c_str(), 0, 0.0f );

			y += dy;
		}

	}

	if ( m_open )
	{
		// draw text entry box background
		int x = 40;
		int y = ATG::g_BackBufferHeight - 40;

		wchar_t prompt[] = L"Chat>";

		m_font->DrawText( x, y, 0xffffff00, prompt );

		if ( !m_outgoingText.empty() )
		{
		// draw outgoing text
			m_font->DrawText( x + m_font->GetTextWidth( prompt ), y, 0xffffff00, m_outgoingText.c_str() );
				
		}
	}
}

//

void ChatPanel::Key( WPARAM key )
{
	if ( key == '\r' ) 
	{
		if ( !m_outgoingText.empty() )
		{
			PlayerList plist = PlayerManager.GetLocalPlayers();
			Player * player = plist.empty() ? NULL : plist[0];
			ReceiveLine( m_outgoingText, player );
			SendPacket();
			m_outgoingText.clear();
		}
	}
	else if ( key == 8 )
	{
		if ( m_outgoingText.size() > 0 )
		{
			m_outgoingText.erase( m_outgoingText.size()-1 );
		}
	}
	else
	{
		switch ( key )
		{
		case '`':
		case '\t':
			{
			int dummy = 1;
			}
			break;
		default:
			m_outgoingText += key;
			break;
		}
	}
}

//

void ChatPanel::KeyUp( WPARAM keyCode )
{
	if ( keyCode == VK_RETURN )
	{
		if ( !m_outgoingText.empty() )
		{
			ReceiveLine( m_outgoingText, PlayerManager.GetLocalPlayers()[0] );
			SendPacket();
			m_outgoingText.clear();
		}
	}
	else
	{
		m_outgoingText += keyCode;
	}
}

//

void ChatPanel::SendPacket( void )
{
	RawPacket packet;
	packet.WriteByte( NetMessage::Chat );

	int length = m_outgoingText.size();
	int textSize = length * sizeof( m_outgoingText[0] );

// variable length packet, gotta write the size in there.
	int packetSize = 1 + sizeof( packetSize ) + sizeof( length ) + textSize;
	packet.WriteBlock( &packetSize, sizeof( packetSize ) );
	packet.WriteBlock( &length, sizeof( length ) );
	packet.WriteBlock( m_outgoingText.c_str(), textSize );

	if ( Network.IsServer() )
	{
		Network.SendToClients( packet );
	}
	else
	{
		Network.SendToServer( packet );
	}
}

//

void ChatPanel::ReceiveLine( const std::wstring & text, Player * player )
{
	const wchar_t * name;

	if ( player )
	{
		name = player->GetGamerTag();
	}
	else
	{
		name = L"unknown";
	}

	TextLine tl;
	tl.m_color = player ? player->GetTeamColor() : 0xffffffff;
	tl.m_text = name;
	tl.m_text += L": ";
	tl.m_text += text;
	tl.m_timer = m_textDuration;

	AddLine( tl );
}

//

void ChatPanel::ReceiveLine( const std::wstring & text, const std::wstring & sender )
{
	PlayerList pl = PlayerManager.GetPlayerList();
	Player * player = NULL;
	FOREACH(PlayerList, pl, it)
	{
		Player* p = *it;
		if ( p && sender.compare( p->GetGamerTag() ) == 0 )
		{
			player = p;
			break;
		}
	}

	if ( player )
	{
		ReceiveLine( text, player );
	}
	else
	{
		TextLine tl;
		tl.m_color = 0xffffffff;
		tl.m_text = L"(PM) ";
		tl.m_text += sender;
		tl.m_text += L": ";
		tl.m_text += text;
		tl.m_timer = m_textDuration;

		AddLine( tl );
	}
}

//

void ChatPanel::AddLine( const TextLine & tl )
{
// break up if necessary
	const int maxLineLength = 80;
	if ( tl.m_text.size() > maxLineLength )
	{
		int startIdx = 0;

		int numLines = 1 + tl.m_text.size() / maxLineLength;
		for ( int i = 0; i < numLines; i++, startIdx += maxLineLength )
		{
			TextLine nl;
			nl.m_color = tl.m_color;
			nl.m_text = tl.m_text.substr( startIdx, __min( maxLineLength, tl.m_text.size() - startIdx ) );
			nl.m_timer = m_textDuration;
			m_incomingLines.push_back( nl );
		}
	}
	else
	{
		m_incomingLines.push_back( tl );
	}


	while ( m_incomingLines.size() > 8 )
	{
		m_incomingLines.pop_front();
	}
}

//

void ChatPanel::AddLine( const std::wstring & text, unsigned int color )
{
	std::wstring addText;
	if ( text[text.length()-1] == '\n' )
	{
		addText = text.substr( 0, text.length() - 1 );
	}
	else
	{
		addText = text;
	}

	TextLine tl;
	tl.m_text = addText;
	tl.m_color = color;
	tl.m_timer = m_textDuration;
	AddLine( tl );
}

//

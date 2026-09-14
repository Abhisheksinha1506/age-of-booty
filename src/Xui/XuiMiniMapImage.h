#pragma once

#include "CustomXuiClass.h"
#include "Util\Events.h"

struct OverlayTile
{
	int imageIndex;
	float scale;
	Vector2 position;
};

typedef std::vector<OverlayTile> OverlayTileVector;

// Allow multiple instances of this control
class XuiMiniMapImage : public CXuiControlImpl
{
public: // Public member functions --------------------------------------------

    XUI_IMPLEMENT_CLASS(XuiMiniMapImage, L"MiniMapImage", XUI_CLASS_CONTROL);

    XUI_BEGIN_MSG_MAP()
        XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_RENDER(OnRender)
    XUI_END_MSG_MAP()

	XuiMiniMapImage();
	~XuiMiniMapImage();

	// change map being viewed
	void SetMapId(MapId mapId);

	static XuiMiniMapImage* FromObject( HXUIOBJ obj )
	{
		void* ptr = NULL;
		XuiElementGetUserData(obj, &ptr);
		return (XuiMiniMapImage*)ptr;
	}

	void SetDirty() { m_dirty = true; }

protected: // Protected member functions --------------------------------------

	// Todo: is there a built-in way to convert HXUIOBJ to instance pointer?
	void SetInstance()
	{
		assert(m_hObj != NULL);
		// store class pointer in HXUIOBJ user data
		HRESULT hr = XuiElementSetUserData(m_hObj, this);
		assert(hr == S_OK);
	}

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	HRESULT OnDestroy();
	HRESULT OnRender(XUIMessageRender* data, BOOL& handled);

	void RebuildMiniMap( const MapFile *input );
	void RebuildInGameOverlay( const MapFile *input );
	void RebuildCachedTownResources();

	void ReleaseBuffer();
	void ReleaseInGameBuffer();

private: // Private member variables ------------------------------------------

	friend struct RenderMiniMap;

	PlayerId				m_creatorId;
	MapId					m_mapId;						// which map we're currently showing
	LPDIRECT3DTEXTURE9		m_texture;						// sheet of tile images
	LPDIRECT3DVERTEXBUFFER9	m_vertexBuffer;					// list of vertices to draw
	LPDIRECT3DINDEXBUFFER9	m_indexBuffer;
	unsigned				m_numQuads;						// number of tiles to draw
	unsigned				m_inGameMaxVerts;				// number of vertices allocated
	LPDIRECT3DVERTEXBUFFER9 m_inGameVertexBuffer;			// dynamic vertices based on current game
	LPDIRECT3DINDEXBUFFER9	m_inGameIndexBuffer;
	unsigned				m_inGameNumQuads;				// number of tiles to draw
	float				m_oldWidth;						// size of minimap last time cached items were built
	float				m_oldHeight;
	OverlayTileVector		m_cachedTownResources;			// active resource tiles for towns
	bool					m_cachedTownResourcesInvalid;	// flag to hold when to rebuild the cache
	bool				m_dirty;
	bool				m_specificMap;					// set (true) when viewing speicific maps
														// opposed to the current state of the world
};

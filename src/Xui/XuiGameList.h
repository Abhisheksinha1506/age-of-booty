#pragma once

#include "CustomXuiClass.h"
//#include "xuiapp.h" // CXuiListImpl
#include "Network\NetGameList.h"

//-----------------------------------------------------------------------------
// Select game for SystemLink
//-----------------------------------------------------------------------------

class XuiChooseGame : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiChooseGame();
	virtual ~XuiChooseGame();

	static void RegisterControls();

	class GameList : public CXuiListImpl
	{
	public:

		typedef std::vector<NetGameList::Item> ItemList;
		ItemList m_list; // local (non-volatile) copy of items

	    XUI_IMPLEMENT_CLASS(GameList, L"GameList", XUI_CLASS_LIST);

		XUI_BEGIN_MSG_MAP()
			XUI_ON_XM_INIT(OnInit)
			XUI_ON_XM_DESTROY(OnDestroy);
			XUI_ON_XM_GET_SOURCE_TEXT(OnGetSourceDataText)
			XUI_ON_XM_GET_ITEMCOUNT_ALL(OnGetItemCountAll)
#if 0
			// PRESS waits for animation to complete
			// PRESSING is sent immediately when the button is pressed
			//XUI_ON_XM_NOTIFY_PRESS_EX(OnNotifyPress);
			XUI_ON_XM_NOTIFY_PRESSING(OnNotifyPressing);
#endif
		XUI_END_MSG_MAP()

		const NetGameList::Item* Get(unsigned index)
		{
			if (index < m_list.size())
			{
				return &m_list[index];
			}
			return NULL;
		}

		// Todo: is there a built-in way to convert HXUIOBJ to instance pointer?
		void SetInstance()
		{
			assert(m_hObj != NULL);
			// store XuiChooseGame pointer in HXUIOBJ user data
			int hr = XuiElementSetUserData(m_hObj, this);
			assert(hr == 0);
		}
		static GameList* FromObject( HXUIOBJ obj )
		{
			void* ptr = NULL;
			XuiElementGetUserData(obj, &ptr);
			return (GameList*)ptr;
		}

	protected:

		void __fastcall OnUpdate();

		void UpdateList();

	public:

		GameList();
		virtual ~GameList();

		BaseFunctor0 UpdateFunctor()
		{
			return Functor<GameList>(this, &GameList::OnUpdate);
		}

		HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
		HRESULT OnDestroy();

		// These get called every frame
		HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL& bHandled);
		HRESULT OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL& bHandled);

	private:

	};

	BaseFunctor0 UpdateFunctor()
	{
		return Functor<XuiChooseGame>(this, &XuiChooseGame::OnUpdate);
	}

	BaseFunctor0 JoinFailedFunctor()
	{
		return Functor<XuiChooseGame>(this, &XuiChooseGame::OnJoinFailed);
	}

	void __fastcall OnJoinFailed();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

	GameList* GetListPointer()
	{
		return GameList::FromObject(m_GameList);
	}

	void __fastcall OnUpdate();

private: // Private member functions ------------------------------------------

	void InitializeMembers();

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;
	XuiStateObject m_GameList;
	//GameList* m_customList;
};

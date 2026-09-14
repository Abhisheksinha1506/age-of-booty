#pragma once

//#include "xuiapp.h" // CXuiListImpl

/* ---------- constants */

#define kLobbyListResourceName		L"PlayerList"

// image file paths for the player list skin
#define VOICE_ACTIVE_IMG			L"voice_active.png"
#define VOICE_SILENT_IMG			L"voice_silent.png"
#define VOICE_MUTE_IMG				L"voice_mute.png"
#define VOICE_PRIVATE_CHAT_IMG		L"voice_private_chat.png"
#define PARTY_LEADER_IMG			L"LeaderCOA.png"

//-----------------------------------------------------------------------------
// LobbyList
//
// list of player slots
// slots can be configured by the host
// they can be filled by local, network or computer players
//
//-----------------------------------------------------------------------------

class LobbyList : public CXuiListImpl
{
	// constants
	public:
		enum TextDataAssociation
		{
			PlayerName= 0,
		};
		
		enum ImageDataAssociation
		{
			TeamLogo= 0,
			VoiceStatus,
			PartyLeader,
		};
		
	// data
	private:
		long mDisplayedItemCount;
	
	// methods
	public:
		XUI_IMPLEMENT_CLASS(LobbyList, L"PlayerSlotList", XUI_CLASS_LIST);

		XUI_BEGIN_MSG_MAP()
			XUI_ON_XM_INIT(OnInit)
			XUI_ON_XM_DESTROY(OnDestroy)
			XUI_ON_XM_NOTIFY_PRESS_EX(OnNotifyPressEx)
			XUI_ON_XM_GET_SOURCE_TEXT(OnGetSourceDataText)
			XUI_ON_XM_GET_ITEMCOUNT_ALL(OnGetItemCountAll)
			XUI_ON_XM_GET_SOURCE_IMAGE(OnGetSourceDataImage)
			XUI_ON_XM_NOTIFY_SELCHANGED(OnSelectChanged)
		XUI_END_MSG_MAP()

		LobbyList(void);
		~LobbyList(void);

		PlayerId GetSelectedPlayer(void);
		
		static void UpdatePlayerListCursor(long oldItemIndex, long selectedItemIndex, HXUIOBJ hRootObj= NULL);

		protected:

			virtual HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
			virtual HRESULT OnDestroy(void);
			virtual HRESULT OnNotifyPressEx(HXUIOBJ hObj, XUINotifyPress *msg, BOOL &bHandled);
			virtual HRESULT OnGetSourceDataImage(XUIMessageGetSourceImage *pGetSourceImageData, BOOL &bHandled);
			virtual HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL &bHandled);
			virtual HRESULT OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled);
			virtual HRESULT OnSelectChanged(HXUIOBJ hObj, XUINotifySelChanged* pData, BOOL &bHandled);
			
			inline BaseFunctor0 UpdateFunctor(void) { return Functor<LobbyList>(this,&LobbyList::OnUpdate); }
			void __fastcall OnUpdate(void);
			
			long GetDesiredItemCount(void);
};

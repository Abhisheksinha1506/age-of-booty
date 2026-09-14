#pragma once

#include "CustomXuiClass.h"
#include "Network\Network.h"

//-----------------------------------------------------------------------------

class XuiBuddyDialog : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiBuddyDialog();
	virtual ~XuiBuddyDialog();

	static void RegisterControls();

	class BuddyList : public CXuiListImpl
	{
	public:

		NetworkClass::GamespyBuddyList m_list; // local (non-volatile) copy of items
		std::vector<std::wstring> m_listText;

	    XUI_IMPLEMENT_CLASS(BuddyList, L"BuddyList", XUI_CLASS_LIST);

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

		const NetworkClass::GamespyBuddyInfo* Get(unsigned index)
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
		static BuddyList* FromObject( HXUIOBJ obj )
		{
			void* ptr = NULL;
			XuiElementGetUserData(obj, &ptr);
			return (BuddyList*)ptr;
		}

	protected:

		void __fastcall OnUpdate();

		void UpdateList();

	public:

		BuddyList();
		virtual ~BuddyList();

		BaseFunctor0 UpdateFunctor()
		{
			return Functor<BuddyList>(this, &BuddyList::OnUpdate);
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
		return Functor<XuiBuddyDialog>(this, &XuiBuddyDialog::OnUpdate);
	}

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

	BuddyList* GetListPointer()
	{
		return BuddyList::FromObject(m_BuddyList);
	}

	void __fastcall OnUpdate();
	void __fastcall HandleMessageDialog( XuiDialogReturnStruct &result );

private: // Private member functions ------------------------------------------

	void InitializeMembers();

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;
	XuiStateObject m_BuddyList;

	std::wstring m_SelectedBuddyNickname;
};

#pragma once

#include "CustomXuiClass.h"
#include <queue>

struct ToastPanel;

class ToastMessage
{
public:
	ToastMessage( const wchar_t* message );
	~ToastMessage();

	const wchar_t* GetMessage();

private:
	wchar_t* m_message;
};

//-----------------------------------------------------------------------------

class XuiToast : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiToast();
	virtual ~XuiToast();

	static XuiToast* GetSingletonPtr();
	static void ShowToast( const WCHAR* message );

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual HRESULT DestroyInstance();
	virtual bool HandleInit( HXUIOBJ hObj );

	BaseFunctor0 UpdateFunctor()
	{
		return Functor<XuiToast>(this,&XuiToast::OnUpdate);
	}

	void __fastcall OnUpdate();

private: // Private member functions ------------------------------------------

	void InitializeMembers();

	void __fastcall OnPlayerEvent( BaseSignal *data );

private:

	static XuiToast* m_Instance;

	typedef std::queue<ToastMessage*> MessageQueue;
	MessageQueue m_toastMessageQueue;

	ToastPanel* m_currentToastPanel;

	float m_toastMessageTime;
	bool m_toastMessageExpired;
};
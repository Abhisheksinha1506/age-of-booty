#pragma once

// Singleton
extern class SignInClass SignIn;

class SignInClass
{
public:

	SignInClass()
	{
		assert( this == &SignIn );
		m_showingUI = false;
	}

	~SignInClass();

	void Initialize();
	void Update();

	static bool IsSignedIn(int index);
	static bool IsSignedInToLive(int index);
	static bool IsGuest(int index);
	static bool IsEveryoneSignedInToLive(void);

#if 0
	unsigned NumLocalUsers()
	{
		ERROR("Todo: not implemented?\n");
		return 0;
	}
	unsigned NumNetworkUsers()  // Xbox Live or System Link
	{
		ERROR("Todo: not implemented?\n");
		return 0;
	}

	// returns total number users signed in
	unsigned NumSignedIn()
	{
		return NumLocalUsers() + NumNetworkUsers();
	}
#endif

	bool IsShowingUI() const
	{
		return m_showingUI;
	}

private:

	HANDLE m_notifyHandle;
	bool m_showingUI;

};

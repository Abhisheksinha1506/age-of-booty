#pragma once 

extern class InputClass Input;
extern EventSource1 SystemUI;
//BASE CLASSES///////////////////////////////////////////////////////////
struct InputBaseRequest
{
	bool isActive;	// overlapped request is pending
	bool isWaiting;	// callback request is pending

	InputBaseRequest()
	{
		Reset();
	}

	void Reset()
	{
		isActive = false;
		isWaiting = false;
	}

	void BeginWait()
	{
		ASSERT( isActive && !isWaiting );
		isActive = false;
		isWaiting = true;
	}
	void EndWait()
	{
		ASSERT( !isActive && isWaiting );
		isActive = false;
		isWaiting = false;
	}

	bool IsBusy() const
	{
		return isActive || isWaiting;
	}
};

//RESULT CLASSES///////////////////////////////////////////////////////////
struct KeyboardRequestResult;
struct DeviceRequestResult;

//REQUEST CLASSES///////////////////////////////////////////////////////////
struct InputKeyboardRequest: public InputBaseRequest
{
	BaseFunctor1<KeyboardRequestResult&> callback;
	XOVERLAPPED overlapped;
	DWORD ioMessage;
	DWORD userIndex;

	WCHAR result[256]; //needs to be a WCHAR to recieve input from the Keyboard UI
	InputKeyboardRequest(): InputBaseRequest() 
	{
		callback.Clear();
		ioMessage = 0;
		userIndex = -1;
		ZeroMemory( &overlapped, sizeof(XOVERLAPPED) );
	}
};

struct InputDeviceRequest: public InputBaseRequest
{
	BaseFunctor1<DeviceRequestResult&> callback;
	XOVERLAPPED overlapped;
	XCONTENTDEVICEID deviceId;
	DWORD ioMessage;
	DWORD userIndex;
	ULONGLONG size;

	InputDeviceRequest(): InputBaseRequest()
	{
		callback.Clear();
		userIndex = -1;
		deviceId = XCONTENTDEVICE_ANY;
		ZeroMemory( &overlapped, sizeof(XOVERLAPPED) );
		ioMessage = 0;
		size = 0;
	}
};

//INPUT CLASS///////////////////////////////////////////////////////////
//ToDo: One device request at a time?
class InputClass
{
public:
	typedef BaseFunctor1<KeyboardRequestResult&> KeyboardCallback;
	typedef BaseFunctor1<DeviceRequestResult&> DeviceCallback;

public:
	enum StringVerifyStatus
	{ 
		STRING_VERIFY_GOOD, 
		STRING_VERIFY_BAD, 
		STRING_VERIFY_NOTCHECKED 
	};

public:

	EventSource1 DeviceEvents;

	InputClass()
	{
		assert( this == &::Input );
	}

	~InputClass()
	{

	}

	void Initialize();

	void Update();

	///<summary>
	///Input: [BaseFunctor] Callback function to be called upon completion of Keyboard display
	///		  [DWORD] user index of the requestor
	///		  [DWORD] which type of keyboard to display VKBD_DEFAULT by default
	///		  [WCHAR*] the text which will be in the input field when displaye, can be NULL
	///		  [WCHAR*] the text which will be displayed as the title of the keyboard, can be NULL
	///		  [WHCAR*] the text which will be displayed as the description of the keyboard, can be NULL
	///		  [int] the length of allowed input.  Must be less than 255
	///Output: will return true if request was successful, false otherwise.  If successful, when the keyboard
	///		   has closed a KeyboardRequestResult will be sent to the callback function as a void pointer.
	///</summary>
	bool RequestKeyboardInput( KeyboardCallback callback, DWORD userIndex, DWORD flags = VKBD_DEFAULT, const WCHAR *defInput=NULL, const WCHAR *title=NULL, const WCHAR *desc=NULL, int length=255 );

	///<summary>
	///Input: [BaseFunctor] callback function to be called after device selector closes
	///		  [DWORD] the user index of the requestor
	///       [unsigned int] the amount of free space required on the device.
	///       [bool] (optional) force show, if true, will make sure the device selector always appears.
	///Output: Will return true if request was successful, false otherwise.  If successful, when the device
	///			selector has closed a DeviceSelectResult will be sent to the callback function as a void poitner.
	///</summary>
	bool RequestDeviceSelector( DeviceCallback callback, DWORD userIndex, ULONGLONG minDeviceSize, bool forceShow = false );

	///<summary>
	///Input: [String<255>*] this is the string to be verified by XBox Live. This string will not be modified.
	///		  [int] this is the user index for the player requesting the verification
	///             this user index will be used to determine whether or not they are connected to
	///             XBox Live.
	///Output: If the user is logged onto live it will perform the string verification process.
	///        If the string is not censored this will return: STRING_VERIFY_GOOD
	///        If the string is not censored this will return: STRING_VERIFY_BAD
	///        If user was not logged onto live this will return: STRING_VERIFY_NOTCHECKED
	///</summary>
	StringVerifyStatus IsStringCensored( const String<255> &input, int userIndex );

	// return (true) if device selector is currently displayed
	bool IsDeviceSelectorActive()
	{
		return m_deviceRequest.IsBusy();
	}

protected:
	//callbacks
	//when a keyboard opration completes it requests XN_SYS_UI events to this callback
	//that way nobody is told a keyboard operation is complete until after the blade retracts.
	void __fastcall OnKeyboardSystemUI( void* data );
	void __fastcall OnDeviceSystemUI( void* data );

	EventSource1& GetSystemUI()
	{
		return SystemUI;
	}

	BaseFunctorVoid KeyboardSystemUIFunctor()
	{
		return FunctorVoid<InputClass>(this, &InputClass::OnKeyboardSystemUI );
	}

	BaseFunctorVoid DeviceSystemUIFunctor()
	{
		return FunctorVoid<InputClass>(this, &InputClass::OnDeviceSystemUI );
	}

private:
	bool SelectDevice( bool forceShow );
	//this function is called when the device request is finished, to prepare the result structure
	//and invoke the callback.
	void FinishDeviceRequest();
	void FinishKeyboardRequest();

	void HandleKeyboardRequest();
	void HandleDeviceRequest();

private:
	InputKeyboardRequest m_keyboardRequest;
	InputDeviceRequest m_deviceRequest;
	
	WCHAR m_keyboardTitleString[256];
	WCHAR m_keyboardMessageString[256];
};

//RESULT class definitions/////////////////////////////////////////////////////
struct KeyboardRequestResult
{
public:
	DWORD overlappedExtendedError;
	String<255> output;

	//whether or not the entered string was verified, and if so, is it ok or not?
	InputClass::StringVerifyStatus strVerifyResult;

	KeyboardRequestResult()
	{
		Clear();
	}

	void Clear()
	{
		overlappedExtendedError = 0;
		strVerifyResult = InputClass::STRING_VERIFY_NOTCHECKED;
		output.Clear();
	}
};

struct DeviceRequestResult
{
public:
	XCONTENTDEVICEID deviceId;

	DeviceRequestResult()
	{
		deviceId = XCONTENTDEVICE_ANY;
	}
};

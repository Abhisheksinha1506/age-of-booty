#pragma once
#include "ClassId.h"

//-----------------------------------------------------------------------------

class BaseSignal
{
public:

	// Require DEFINE_CLASS_ID() in child classes
	virtual ClassId GetClassId() = 0;
};

//-----------------------------------------------------------------------------

// It's safe to assume both pointers are not null.)
typedef void SignalFunction( class SignalHandler* self, BaseSignal& sig );

//-----------------------------------------------------------------------------

class SignalHandler
{
public:

	SignalHandler()
	{
		m_signalFunc = NULL;
	}

	void SetSignalHandler(SignalFunction* func)
	{
		m_signalFunc = func;
	}

	void Signal( BaseSignal& sig )
	{
		if (m_signalFunc != NULL)
		{
			m_signalFunc( this, sig );
		}
	}

private:

	SignalFunction* m_signalFunc;
};

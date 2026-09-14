#pragma once

//
// This functor (aka Delegate) is a mechanism for performing a callback to a specific class member function.
// 

/*
// TODO: this uses a hack to indirectly call foreign member functions?
// if it causes a problem there are other options with virtual functions. 
struct BaseFunctor
{
	// first parameter forces compiler to pass a generic (this) pointer
	typedef void (*FuncPtr)(void*, void*);

	void*	inst;	// Warning: the lifetime of this object must be guaranteed!
	FuncPtr func;

	BaseFunctor()
	{
		inst = NULL;
		func = NULL;
	}

	bool IsValid() const
	{
		return inst != NULL && func != NULL;
	}

	void Clear()
	{
		inst = NULL;
		func = NULL;
	}

	bool Equals(const BaseFunctor& other) const
	{
		return inst == other.inst && func == other.func;
	}

	// Hack to get around function pointer casting.
	void SetFunc( char mem_ptr[4] )
	{
		assert(sizeof(void*) == 4);
		*(void**)&func = *(void**)mem_ptr;
	}

	void Call(void *data)
	{
		func( inst, data );
	}
};
*/

struct BaseFunctor
{
	// first parameter forces compiler to pass a generic (this) pointer
	typedef void (__fastcall *FuncPtr)(void*);

	void*	inst;	// Warning: the lifetime of this object must be guaranteed!
	FuncPtr func;

	BaseFunctor()
	{
		inst = NULL;
		func = NULL;
	}

	bool IsValid() const
	{
		return inst != NULL && func != NULL;
	}

	void Clear()
	{
		inst = NULL;
		func = NULL;
	}

	bool Equals(const BaseFunctor& other) const
	{
		return inst == other.inst && func == other.func;
	}

	// Hack to get around function pointer casting.
	void SetFunc( char mem_ptr[4] )
	{
		assert(sizeof(void*) == 4);
		*(void**)&func = *(void**)mem_ptr;
	}

	void Call()
	{
		func( inst );
	}
};

typedef BaseFunctor BaseFunctor0; // old name

template <typename Type> struct BaseFunctor1
{
	// first parameter forces compiler to pass a generic (this) pointer
	typedef void (__fastcall *FuncPtr)(void*, Type);

	void*	inst;	// Warning: the lifetime of this object must be guaranteed!
	FuncPtr func;

	BaseFunctor1()
	{
		inst = NULL;
		func = NULL;
	}

	bool IsValid() const
	{
		return inst != NULL && func != NULL;
	}

	void Clear()
	{
		inst = NULL;
		func = NULL;
	}

	bool Equals(const BaseFunctor1<Type>& other) const
	{
		return inst == other.inst && func == other.func;
	}

	// Hack to get around function pointer casting.
	void SetFunc( char mem_ptr[4] )
	{
		assert(sizeof(void*) == 4);
		*(void**)&func = *(void**)mem_ptr;
	}

	void Call(Type data)
	{
		func( inst, data );
	}
};

typedef BaseFunctor1<void*> BaseFunctorVoid;

//-----------------------------------------------------------------------------

template <typename Type> struct FunctorVoid : public BaseFunctor1<void*>
{
	FunctorVoid(Type* self, void (__fastcall Type::*f)(void*) )
	{
		inst = self;
		typedef void (__fastcall Type::*FuncPtr)(void*);
		union
		{
			FuncPtr ptr;
			char mem[4];
		};
		ptr = f;
		SetFunc( mem );
	}
};

template <typename Type> struct FunctorSignal : public BaseFunctor1<class BaseSignal*>
{
	FunctorSignal(Type* self, void (__fastcall Type::*f)(BaseSignal*) )
	{
		inst = self;
		typedef void (__fastcall Type::*FuncPtr)(BaseSignal*);
		union
		{
			FuncPtr ptr;
			char mem[4];
		};
		ptr = f;
		SetFunc( mem );
	}
};


template <typename Type> struct Functor : BaseFunctor0
{
	Functor(Type* self, void (__fastcall Type::*f)() )
	{
		inst = self;
		typedef void (__fastcall Type::*FuncPtr)();
		union
		{
			FuncPtr ptr;
			char mem[4];
		};
		ptr = f;
		SetFunc( mem );
	}
};

template <typename Type, typename Data> struct Functor1 : BaseFunctor1<Data>
{
	typedef void (__fastcall Type::*FuncPtr)(Data);

	Functor1(Type* self, FuncPtr f)
	{
		inst = self;
		union
		{
			FuncPtr ptr;
			char mem[4];
		};
		ptr = f;
		SetFunc( mem );
	}
};

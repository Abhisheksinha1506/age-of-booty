#pragma once

template <typename Type> class Singleton
{
private:
	Type* m_pointer;
public:
	Singleton()
	{
		m_pointer = NULL;
	}
	Type& Instance()
	{
		if (m_pointer == NULL)
		{
			m_pointer = new Type();
		}
		return *m_pointer;
	}
};

#define SINGLETON(ClassName) \
	private: static Singleton<ParticleSystem> _singleton; \
	public: static ClassName& Instance() { return _singleton.Instance(); }

#define SINGLETON_INSTANCE(ClassName) Singleton<ClassName> ClassName::_singleton;
#pragma once
#include "Util\Parse.h"
#include "Util\FilePreloader.h"

//-----------------------------------------------------------------------------

inline bool IsIndented(const char* line)
{
	return (line[0] == ' ' || line[0] == '\t');
}

//-----------------------------------------------------------------------------

struct TextParser
{
public:

	static const int Size = 256;

	TextParser()
	{
		m_file = NULL;
		m_recycle = false;
	}
	~TextParser()
	{
		Close();
	}

	void Clear()
	{
		m_recycle = false;
		m_eof = false;
		m_indented = false;
		m_line[0] = 0;
	}

	bool Open(const char* fname)
	{
		bool opened = m_file.Open( fname );
		return opened;
	}
	void Close()
	{
		m_file.Close();
	}

	// search for // comment and terminate string
	static bool StripComment(char* line)
	{
		char* token = strstr(line, "//");
		if (token != NULL)
		{
			*token = 0; // terminate string
			return true;
		}
		return false;
	}

	// non-const value allows users to change the line
	char* GetLine()
	{
		return m_line;
	}

	bool Indented()
	{
		return m_indented;
	}

	// use the current line info for the next ReadLine() call
	void Recycle()
	{
		m_recycle = true;
	}

	bool ReadLine()
	{
		if (m_recycle) // line already parsed?
		{
			m_recycle = false;
			return true;
		}

		Clear();

		char buffer[Size];
		if( m_file.fgets(buffer,sizeof(buffer)) )
		{
			m_indented = (buffer[0]==' ' || buffer[0]=='\t'); // space or tab
			StripComment(buffer);
			StripWhitespace(m_line,sizeof(m_line),buffer);
			return true;
		}
		m_eof = true;
		return false;
	}

protected:

	PreloadedFile m_file;
	bool m_indented;
	bool m_eof;
	bool m_recycle;
	char m_line[ Size ];

};

//-----------------------------------------------------------------------------

template <int Count, int Size> struct PropertyList
{
	int					m_count;
	CharString<Size>	m_list[Count];

	PropertyList()
	{
		m_count = 0;
	}
	int Count()
	{
		return m_count;
	}
	int LineSize()
	{
		return Size;
	}
	void Read(TextParser& file)
	{
		m_count = 0;
		while (file.ReadLine())
		{
			const char* line = file.GetLine();
			if (line[0] == 0)
			{
				continue; // blank line
			}
			else if (file.Indented()) // property?
			{
				if (m_count < Size)
				{
					m_list[m_count++] = line;
				}
				else
				{
					ERROR("PropertyList: too many lines => %s", line);
				}
			}
			else // next block ends property list
			{
				file.Recycle();
				break;
			}
		}
	}
	char* GetLine(int index)
	{
		if (index >= 0 && index < m_count)
		{
			return m_list[index].UnsafePointer();
		}
		return NULL;
	}
};

/*
!@
MIT License

Copyright (c) 2025 Skylicht Technology CO., LTD

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files
(the "Software"), to deal in the Software without restriction, including without limitation the Rights to use, copy, modify,
merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so,
subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

This file is part of the "Skylicht Engine".
https://github.com/skylicht-lab/skylicht-engine
!#
*/

#include "pch.h"
#include "CMemoryWriter.h"

#include <climits>
#include <cstring>

namespace Skylicht
{
	namespace Editor
	{
		CMemoryWriter::CMemoryWriter(const irr::io::path& fileName) :
			m_position(0),
			m_fileName(fileName)
		{
		}

		CMemoryWriter::~CMemoryWriter()
		{
		}

		irr::s32 CMemoryWriter::write(const void* buffer, irr::u32 sizeToWrite)
		{
			if (sizeToWrite == 0)
				return 0;

			if (buffer == NULL || sizeToWrite > INT_MAX ||
				static_cast<unsigned long long>(m_position) + sizeToWrite > LONG_MAX ||
				static_cast<unsigned long long>(m_position) + sizeToWrite > UINT_MAX)
				return 0;

			size_t endPosition = static_cast<size_t>(m_position) + sizeToWrite;
			if (endPosition > m_buffer.size())
				m_buffer.resize(endPosition, 0);

			std::memcpy(m_buffer.data() + m_position, buffer, sizeToWrite);
			m_position = static_cast<long>(endPosition);
			return static_cast<irr::s32>(sizeToWrite);
		}

		bool CMemoryWriter::seek(long finalPos, bool relativeMovement)
		{
			if (relativeMovement)
			{
				if ((finalPos > 0 && m_position > LONG_MAX - finalPos) ||
					(finalPos < 0 && finalPos < -m_position))
					return false;

				finalPos += m_position;
			}

			if (finalPos < 0 || static_cast<unsigned long long>(finalPos) > UINT_MAX)
				return false;

			m_position = finalPos;
			return true;
		}

		long CMemoryWriter::getPos() const
		{
			return m_position;
		}

		const irr::io::path& CMemoryWriter::getFileName() const
		{
			return m_fileName;
		}

		const irr::u8* CMemoryWriter::getData() const
		{
			return m_buffer.empty() ? NULL : m_buffer.data();
		}

		irr::u32 CMemoryWriter::getSize() const
		{
			return static_cast<irr::u32>(m_buffer.size());
		}

		void CMemoryWriter::clear()
		{
			m_buffer.clear();
			m_position = 0;
		}
	}
}


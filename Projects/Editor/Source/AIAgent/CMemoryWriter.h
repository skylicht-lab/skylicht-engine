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

#pragma once

#include "IWriteFile.h"
#include <vector>

namespace Skylicht
{
	namespace Editor
	{
		class CMemoryWriter : public irr::io::IWriteFile
		{
		protected:
			std::vector<irr::u8> m_buffer;
			long m_position;
			irr::io::path m_fileName;

		public:
			// The name is metadata only; no file is created.
			CMemoryWriter(const irr::io::path& fileName = "");
			virtual ~CMemoryWriter();

			virtual irr::s32 write(const void* buffer, irr::u32 sizeToWrite) override;
			virtual bool seek(long finalPos, bool relativeMovement = false) override;
			virtual long getPos() const override;
			virtual const irr::io::path& getFileName() const override;

			// Binary data without an added null terminator; NULL when empty.
			// Valid until the next write, clear, or destruction.
			const irr::u8* getData() const;
			irr::u32 getSize() const;
			void clear();
		};
	}
}


/*
!@
MIT License

Copyright (c) 2020 Skylicht Technology CO., LTD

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

#ifdef BUILD_SKYLICHT_NETWORK

#include <string>
#include <vector>

namespace Skylicht
{
	namespace Editor
	{
		class CHttpRequest
		{
		public:
			struct SParam
			{
				std::string Param;
				std::string Value;
			};

			enum class EParseResult
			{
				Incomplete,
				Complete,
				Invalid,
				HeaderTooLarge,
				BodyTooLarge
			};

			std::string Header;
			std::string Method;
			std::string Target;
			std::string Version;
			std::string Body;
			bool KeepAlive = false;
			std::vector<SParam> Params;

		protected:
			EParseResult m_result = EParseResult::Incomplete;
			std::string m_buffer;
			std::size_t m_headerSize = 0;
			std::size_t m_bodySize = 0;
			bool m_chunked = false;

			EParseResult parse();

			EParseResult parseChunked();

		public:
			// Read a URL-decoded query parameter from Target; false if absent or malformed.
			bool getQueryParam(const std::string& name, std::string& value) const;

			// Accumulate TCP fragments; complete means both header and body are available.
			EParseResult append(const char* data, std::size_t size);

			// Release the current request and parse the next buffered request, if any.
			EParseResult next();

			bool hasPendingData() const { return !m_buffer.empty(); }
		};
	}
}

#endif

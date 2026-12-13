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

#include "pch.h"
#include "CHttpRequest.h"

#ifdef BUILD_SKYLICHT_NETWORK

#include <sstream>
#include <algorithm>
#include <cctype>

namespace Skylicht
{
	namespace Editor
	{
		namespace
		{
			const std::size_t MaxHeaderSize = 16 * 1024;
			const std::size_t MaxBodySize = 1024 * 1024;
			const std::size_t MaxBufferSize = 2 * 1024 * 1024;

			std::string lowerCase(std::string value)
			{
				for (char& c : value)
					c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
				return value;
			}

			std::string trim(const std::string& value)
			{
				std::size_t start = value.find_first_not_of(" \t");
				if (start == std::string::npos)
					return "";
				return value.substr(start, value.find_last_not_of(" \t") - start + 1);
			}

			bool validField(const std::string& field)
			{
				if (field.empty())
					return false;
				for (unsigned char c : field)
				{
					if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
						(c >= '0' && c <= '9') || std::string("!#$%&'*+-.^_`|~").find(c) != std::string::npos))
						return false;
				}
				return true;
			}
		}


		bool CHttpRequest::getQueryParam(const std::string& name, std::string& value) const
		{
			value.clear();
			std::size_t query = Target.find('?');
			if (query == std::string::npos)
				return false;

			auto decode = [](const std::string& text, std::string& result)
				{
					result.clear();
					for (std::size_t i = 0; i < text.size(); ++i)
					{
						char c = text[i];
						if (c == '%')
						{
							if (i + 2 >= text.size())
								return false;
							auto hex = [](char digit)
								{
									return digit >= '0' && digit <= '9' ? digit - '0' :
										digit >= 'a' && digit <= 'f' ? digit - 'a' + 10 :
										digit >= 'A' && digit <= 'F' ? digit - 'A' + 10 : -1;
								};
							int high = hex(text[i + 1]);
							int low = hex(text[i + 2]);
							if (high < 0 || low < 0 || (high == 0 && low == 0))
								return false;
							c = static_cast<char>(high * 16 + low);
							i += 2;
						}
						else if (c == '+')
							c = ' ';
						result += c;
					}
					return true;
				};

			std::size_t start = query + 1;
			while (start < Target.size())
			{
				std::size_t end = Target.find('&', start);
				if (end == std::string::npos)
					end = Target.size();
				std::size_t equal = Target.find('=', start);
				if (equal == std::string::npos || equal > end)
					equal = end;
				std::string key;
				if (!decode(Target.substr(start, equal - start), key))
					return false;
				if (key == name)
				{
					std::string decoded;
					if (!decode(equal < end ? Target.substr(equal + 1, end - equal - 1) : "", decoded))
						return false;
					value = decoded;
					return true;
				}
				start = end + 1;
			}
			return false;
		}

		CHttpRequest::EParseResult CHttpRequest::append(const char* data, std::size_t size)
		{
			if (size > MaxBufferSize - m_buffer.size())
				return m_result = EParseResult::BodyTooLarge;
			if (size)
				m_buffer.append(data, size);
			if (m_result == EParseResult::Incomplete)
				m_result = parse();
			return m_result;
		}

		CHttpRequest::EParseResult CHttpRequest::next()
		{
			if (m_result != EParseResult::Complete)
				return m_result;
			Header.clear();
			Method.clear();
			Target.clear();
			Version.clear();
			Body.clear();
			Params.clear();
			KeepAlive = false;
			m_headerSize = 0;
			m_bodySize = 0;
			m_chunked = false;
			return m_result = parse();
		}

		CHttpRequest::EParseResult CHttpRequest::parse()
		{
			if (!m_headerSize)
			{
				std::size_t headerEnd = m_buffer.find("\r\n\r\n");
				if (headerEnd == std::string::npos)
					return m_buffer.size() >= MaxHeaderSize ? EParseResult::HeaderTooLarge : EParseResult::Incomplete;
				m_headerSize = headerEnd + 4;
				if (m_headerSize > MaxHeaderSize)
					return EParseResult::HeaderTooLarge;
				Header = m_buffer.substr(0, m_headerSize);
				std::size_t lineEnd = Header.find("\r\n");
				std::istringstream line(Header.substr(0, lineEnd));
				std::string extra;
				if (!(line >> Method >> Target >> Version) || (line >> extra) ||
					!validField(Method) || (Version != "HTTP/1.0" && Version != "HTTP/1.1"))
					return EParseResult::Invalid;

				bool hasLength = false;
				bool hasTransferEncoding = false;
				bool close = false;
				bool keepAlive = false;
				std::size_t lineStart = lineEnd + 2;
				while (lineStart < headerEnd)
				{
					lineEnd = Header.find("\r\n", lineStart);
					std::size_t colon = Header.find(':', lineStart);
					if (colon == std::string::npos || colon >= lineEnd)
						return EParseResult::Invalid;
					SParam param;
					param.Param = Header.substr(lineStart, colon - lineStart);
					param.Value = trim(Header.substr(colon + 1, lineEnd - colon - 1));
					if (!validField(param.Param))
						return EParseResult::Invalid;
					for (unsigned char c : param.Value)
						if ((c < 32 && c != '\t') || c == 127)
							return EParseResult::Invalid;
					Params.push_back(param);
					std::string name = lowerCase(param.Param);
					if (name == "content-length")
					{
						// Reject duplicate lengths rather than accept ambiguous framing.
						if (hasLength || param.Value.empty())
							return EParseResult::Invalid;
						hasLength = true;
						for (unsigned char c : param.Value)
						{
							if (c < '0' || c > '9')
								return EParseResult::Invalid;
							if (m_bodySize > (MaxBodySize - (c - '0')) / 10)
								return EParseResult::BodyTooLarge;
							m_bodySize = m_bodySize * 10 + c - '0';
						}
					}
					else if (name == "transfer-encoding")
					{
						if (hasTransferEncoding || lowerCase(param.Value) != "chunked" || Version != "HTTP/1.1")
							return EParseResult::Invalid;
						hasTransferEncoding = true;
						m_chunked = true;
					}
					else if (name == "connection")
					{
						std::istringstream tokens(lowerCase(param.Value));
						std::string token;
						while (std::getline(tokens, token, ','))
						{
							token = trim(token);
							close = close || token == "close";
							keepAlive = keepAlive || token == "keep-alive";
						}
					}
					lineStart = lineEnd + 2;
				}
				if (hasLength && hasTransferEncoding)
					return EParseResult::Invalid;
				KeepAlive = !close && (Version == "HTTP/1.1" || keepAlive);
			}
			if (m_chunked)
				return parseChunked();
			if (m_buffer.size() - m_headerSize < m_bodySize)
				return EParseResult::Incomplete;
			Body = m_buffer.substr(m_headerSize, m_bodySize);
			m_buffer.erase(0, m_headerSize + m_bodySize);
			return EParseResult::Complete;
		}

		CHttpRequest::EParseResult CHttpRequest::parseChunked()
		{
			std::size_t offset = m_headerSize;
			std::string body;
			while (true)
			{
				std::size_t lineEnd = m_buffer.find("\r\n", offset);
				if (lineEnd == std::string::npos)
					return m_buffer.size() - offset >= MaxHeaderSize ? EParseResult::HeaderTooLarge : EParseResult::Incomplete;
				if (lineEnd - offset > MaxHeaderSize)
					return EParseResult::HeaderTooLarge;
				std::string sizeText = m_buffer.substr(offset, lineEnd - offset);
				sizeText = sizeText.substr(0, sizeText.find(';'));
				if (sizeText.empty())
					return EParseResult::Invalid;
				std::size_t chunkSize = 0;
				for (unsigned char c : sizeText)
				{
					int digit = c >= '0' && c <= '9' ? c - '0' :
						c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
					if (digit < 0)
						return EParseResult::Invalid;
					if (chunkSize > (MaxBodySize - digit) / 16)
						return EParseResult::BodyTooLarge;
					chunkSize = chunkSize * 16 + digit;
				}
				offset = lineEnd + 2;
				if (!chunkSize)
				{
					std::size_t trailerStart = offset;
					while (true)
					{
						lineEnd = m_buffer.find("\r\n", offset);
						if (lineEnd == std::string::npos)
							return m_buffer.size() - trailerStart >= MaxHeaderSize ? EParseResult::HeaderTooLarge : EParseResult::Incomplete;
						if (lineEnd + 2 - trailerStart > MaxHeaderSize)
							return EParseResult::HeaderTooLarge;
						if (lineEnd == offset)
						{
							Body = std::move(body);
							m_buffer.erase(0, lineEnd + 2);
							return EParseResult::Complete;
						}
						std::size_t colon = m_buffer.find(':', offset);
						if (colon == std::string::npos || colon >= lineEnd ||
							!validField(m_buffer.substr(offset, colon - offset)))
							return EParseResult::Invalid;
						offset = lineEnd + 2;
					}
				}
				if (chunkSize > MaxBodySize - body.size())
					return EParseResult::BodyTooLarge;
				if (m_buffer.size() - offset < chunkSize + 2)
					return EParseResult::Incomplete;
				if (m_buffer.compare(offset + chunkSize, 2, "\r\n") != 0)
					return EParseResult::Invalid;
				body.append(m_buffer, offset, chunkSize);
				offset += chunkSize + 2;
			}
		}
	}
}

#endif

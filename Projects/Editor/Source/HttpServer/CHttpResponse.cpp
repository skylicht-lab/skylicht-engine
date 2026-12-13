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
#include "CHttpResponse.h"

#ifdef BUILD_SKYLICHT_NETWORK

#include <algorithm>
#include <cctype>

namespace Skylicht
{
	namespace Editor
	{
		CHttpResponse& CHttpResponse::status(int code)
		{
			m_statusCode = code;
			return *this;
		}

		CHttpResponse& CHttpResponse::setParam(const std::string& param, const std::string& value)
		{
			for (auto& field : m_params)
			{
				if (field.first.size() == param.size() &&
					std::equal(param.begin(), param.end(), field.first.begin(),
						[](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }))
				{
					field.second = value;
					return *this;
				}
			}
			m_params[param] = value;
			return *this;
		}

		CHttpResponse& CHttpResponse::setBodyText(const std::string& text)
		{
			m_body = text;
			setParam("Content-Type", "text/plain; charset=utf-8");
			setParam("Content-Length", std::to_string(m_body.size()));
			return *this;
		}

		CHttpResponse& CHttpResponse::setBodyBinary(const void* data, std::size_t size, const std::string& contentType)
		{
			if (size)
				m_body.assign(static_cast<const char*>(data), size);
			else
				m_body.clear();
			setParam("Content-Type", contentType);
			setParam("Content-Length", std::to_string(m_body.size()));
			return *this;
		}

		std::string CHttpResponse::getStatusText() const
		{
			const char* reason = "";
			switch (m_statusCode)
			{
			case 200: reason = "OK"; break;
			case 201: reason = "Created"; break;
			case 202: reason = "Accepted"; break;
			case 204: reason = "No Content"; break;
			case 301: reason = "Moved Permanently"; break;
			case 302: reason = "Found"; break;
			case 304: reason = "Not Modified"; break;
			case 400: reason = "Bad Request"; break;
			case 401: reason = "Unauthorized"; break;
			case 403: reason = "Forbidden"; break;
			case 404: reason = "Not Found"; break;
			case 405: reason = "Method Not Allowed"; break;
			case 413: reason = "Content Too Large"; break;
			case 431: reason = "Request Header Fields Too Large"; break;
			case 500: reason = "Internal Server Error"; break;
			case 501: reason = "Not Implemented"; break;
			case 503: reason = "Service Unavailable"; break;
			}
			return std::to_string(m_statusCode) + " " + reason;
		}

		std::string CHttpResponse::build(bool includeBody) const
		{
			CHttpResponse response = *this;
			response.setParam("Content-Length", std::to_string(m_body.size()));
			std::string data = "HTTP/1.1 " + getStatusText() + "\r\n";
			for (const auto& param : response.m_params)
				data += param.first + ": " + param.second + "\r\n";
			return data + "\r\n" + (includeBody ? m_body : "");
		}
	}
}

#endif

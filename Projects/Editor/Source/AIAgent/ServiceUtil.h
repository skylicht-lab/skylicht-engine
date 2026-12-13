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

#ifdef BUILD_SKYLICHT_NETWORK

#include "HttpServer/CHttpResponse.h"
#include "HttpServer/CHttpRequest.h"
#include "HttpServer/CHttpRoute.h"
#include "Serializable/CObjectSerializable.h"
#include "CMemoryWriter.h"

namespace Skylicht
{
	namespace Editor
	{
		// Parse a decimal integer with an optional sign; reject whitespace, trailing data and overflow.
		// Leave value unchanged on failure.
		bool tryParseInt(const std::string& text, int& value);

		// Keep value as the default when the parameter is absent; return false for invalid input.
		bool getQueryInt(const CHttpRequest& request, const char* name, int& value);

		// Parse a finite float; reject whitespace, trailing data and overflow.
		bool tryParseFloat(const std::string& text, float& value);

		// Keep value as the default when the parameter is absent.
		bool getQueryFloat(const CHttpRequest& request, const char* name, float& value);

		// Serialize the object as XML with a BOM and copy it into a 200 XML response.
		void setResponse(CHttpResponse& response, CObjectSerializable* object);

		// Copy XML bytes, including the BOM, into a 200 XML response.
		void setResponse(CHttpResponse& response, CMemoryWriter* file);

		// Copy each output property's name and description into the route metadata.
		void getOutputDescription(CHttpRoute* route, CObjectSerializable* outputData);
	}
}

#endif

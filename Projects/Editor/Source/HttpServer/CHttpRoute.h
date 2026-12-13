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

#include "CHttpRequest.h"
#include "CHttpResponse.h"
#include <functional>
#include <string>
#include <vector>

namespace Skylicht
{
	namespace Editor
	{
		class CHttpRoute
		{
		protected:
			std::string m_method;
			std::string m_path;

		public:
			std::string Description;
			std::vector<std::string> Inputs;
			std::vector<std::string> Outputs;

			// Called synchronously on the editor thread. Do not retain these references.
			std::function<void(const CHttpRequest&, CHttpResponse&)> OnResponse;

			CHttpRoute(const std::string& method, const std::string& path) :
				m_method(method),
				m_path(path)
			{
			}

			virtual ~CHttpRoute()
			{
			}

			const std::string& getMethod() const { return m_method; }

			const std::string& getPath() const { return m_path; }
		};
	}
}

#endif

/*
!@
MIT License

Copyright (c) 2019 Skylicht Technology CO., LTD

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files
(the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify,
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
#include "CCanvas.h"
#include "Graphics2D/CGraphics2D.h"
#include "Projective/CProjective.h"

#include "GUISystem/CGUILayoutSystem.h"
#include "GUISystem/CGUIOpacitySystem.h"

#include "Utils/CStringImp.h"

namespace Skylicht
{
	CCanvas::CCanvas() :
		m_sortDepth(0),
		m_scaleGUI(1.0f),
		m_haveScaleGUI(false),
		m_is3DBillboard(false),
		m_renderCamera(NULL),
		m_currentMask(NULL),
		IsInEditor(false),
		DrawOutline(false)
	{
		CGraphics2D* g = CGraphics2D::getInstance();
		float w = (float)g->getScreenSize().Width;
		float h = (float)g->getScreenSize().Height;

		// default rect is fullscreen
		m_rect = core::rectf(0.0f, 0.0f, w, h);
		m_defaultRect = m_rect;

		m_entityMgr = new CEntityPrefab();

		// add root
		m_root = new CGUIElement(this, NULL, m_rect);
		m_root->setDock(EGUIDock::DockFill);
		m_root->setName("Root");

		m_systems.push_back(new CGUILayoutSystem());
		m_systems.push_back(new CGUIOpacitySystem());

		for (IEntitySystem* system : m_systems)
		{
			system->init(NULL);
		}

		// add this canvas
		CGraphics2D::getInstance()->addCanvas(this);
	}

	CCanvas::~CCanvas()
	{
		for (IEntitySystem* system : m_systems)
		{
			delete system;
		}
		m_systems.clear();

		// remove all entity gui
		delete m_root;

		delete m_entityMgr;

		// remove this canvas
		CGraphics2D::getInstance()->removeCanvas(this);
	}

	void CCanvas::onDestroy()
	{
		// remove this canvas
		CGraphics2D::getInstance()->removeCanvas(this);
	}

	void CCanvas::initComponent()
	{
	}

	void CCanvas::updateComponent()
	{
	}

	void CCanvas::onResize()
	{
		// layout on 2d ui
		if (m_renderCamera && m_renderCamera->getProjectionType() == CCamera::OrthoUI)
		{
			// get current screen size
			CGraphics2D* g = CGraphics2D::getInstance();
			core::dimension2du s = g->getScreenSize();

			float w = (float)s.Width;
			float h = (float)s.Height;

			// update the root rect
			m_rect = core::rectf(0.0f, 0.0f, w, h);
			m_root->setRect(m_rect);

			if (m_haveScaleGUI)
				applyGUIScale(m_scaleGUI);
		}
	}

	void CCanvas::updateEntities()
	{
		for (u32 i = 0; i < MAX_ENTITY_DEPTH; i++)
		{
			m_depth[i].reset();
		}

		CEntity** entities = m_entityMgr->getEntities();
		int numEntity = m_entityMgr->getNumEntities();

		int maxDepth = 0;

		for (int i = 0; i < numEntity; i++)
		{
			CEntity* entity = entities[i];
			if (entity->isAlive())
			{
				CWorldTransformData* world = GET_ENTITY_DATA(entity, CWorldTransformData);

				m_depth[world->Depth].push(entity);

				if (maxDepth < world->Depth)
					maxDepth = world->Depth;

				if (world->ParentIndex != -1)
					world->Parent = GET_ENTITY_DATA(entities[world->ParentIndex], CWorldTransformData);
				else
					world->Parent = NULL;
			}
		}

		m_alives.reset();

		// copy and sort the alives by depth
		int count = 0;
		for (int i = 0; i <= maxDepth; i++)
		{
			CEntity** entitiesPtr = m_depth[i].pointer();

			for (int j = 0, n = m_depth[i].count(); j < n; j++)
				m_alives.push(entitiesPtr[j]);
		}

		// update systems
		for (IEntitySystem* system : m_systems)
		{
			system->beginQuery(NULL);
			system->onQuery(NULL, m_alives.pointer(), m_alives.count());
			system->update(NULL);
		}
	}

	const int INSIDE = 0; // 0000
	const int LEFT = 1;   // 0001
	const int RIGHT = 2;  // 0010
	const int BOTTOM = 4; // 0100
	const int TOP = 8;    // 1000

	int computeCode(float px, float py, float x, float y, float w, float h)
	{
		int code = INSIDE;

		if (px < x)
			code |= LEFT;
		else if (px > w)
			code |= RIGHT;
		if (py < y)
			code |= TOP;
		else if (py > h)
			code |= BOTTOM;

		return code;
	}

	bool CCanvas::isClipped(CGUIElement* element)
	{
		const core::matrix4& world = element->getAbsoluteTransform();
		const core::rectf& r = element->getRect();

		core::vector3df p1(r.UpperLeftCorner.X, r.UpperLeftCorner.Y, 0.0f);
		core::vector3df p2(r.LowerRightCorner.X, r.LowerRightCorner.Y, 0.0f);

		world.transformVect(p1);
		world.transformVect(p2);

		const core::rectf& screen = m_root->getRect();

		float x = 0.0f;
		float y = 0.0f;
		float w = screen.getWidth();
		float h = screen.getHeight();

		int code1 = computeCode(p1.X, p1.Y, x, y, w, h);
		int code2 = computeCode(p2.X, p2.Y, x, y, w, h);

		if ((code1 == 0) && (code2 == 0))
			return false;
		else if (code1 & code2)
			return true;

		return false;
	}

	void CCanvas::render(CCamera* camera)
	{
		m_renderCamera = camera;
		m_currentMask = NULL;

		// render
		std::stack<CGUIElement*> renderEntity;
		renderEntity.push(m_root);

		CGUIMask* parentMask = NULL;
		CGUIElement* entity = NULL;
		CGUIElement* parent = NULL;

		int renderOrder = 0;

		while (renderEntity.size() > 0)
		{
			entity = renderEntity.top();
			renderEntity.pop();

			if (entity->isVisible() == false)
				continue;

			entity->update(camera);

			parent = entity->getParent();
			if (parent != NULL)
			{
				parentMask = parent->getMask();
				if (parentMask == NULL)
					parentMask = parent->getCurrentMask();
			}

			if (entity->getMask() != NULL)
				entity->applyCurrentMask(entity->getMask());
			else
				entity->applyCurrentMask(parentMask);

			CGUIMask* mask = entity->getCurrentMask();
			if (mask != NULL && mask->isVisible())
			{
				if (m_currentMask != mask)
				{
					// clear last mask to apply new mask
					if (m_currentMask)
						m_currentMask->endMaskTest();
					m_currentMask = mask;

					mask->applyParentClip(parentMask);
					mask->beginMaskTest(camera);
				}
			}
			else
			{
				// clear last mask
				if (m_currentMask)
				{
					m_currentMask->endMaskTest();
					m_currentMask = NULL;
				}
			}

			// check clipped and render
			if (!isClipped(entity))
				entity->render(camera);

			// update render order for UI Hitest
			entity->m_renderOrder = renderOrder++;

			// we use stack to render parent -> child
			// so we must inverse render position because stack = Last-In First-Out (LIFO)
			for (int i = (int)entity->m_childs.size() - 1; i >= 0; i--)
				renderEntity.push(entity->m_childs[i]);
		}

		// flush last mask
		if (m_currentMask)
		{
			m_currentMask->endMaskTest();
			m_currentMask = NULL;
		}
	}

	CGUIElement* CCanvas::getHitTest(CCamera* camera, float x, float y, const core::recti& viewport)
	{
		core::matrix4 billboardMatrix;
		core::matrix4 world;

		if (camera->getProjectionType() != CCamera::OrthoUI)
		{
			// Calculate billboard matrix
			// this is invert view camera
			const core::matrix4& cameraTransform = camera->getGameObject()->getTransform()->getRelativeTransform();

			// look vector
			core::vector3df cameraPosition = cameraTransform.getTranslation();
			core::vector3df look(0.0f, 0.0f, -1.0f);
			cameraTransform.rotateVect(look);
			look.normalize();

			// up vector
			core::vector3df up(0.0f, 1.0f, 0.0f);
			cameraTransform.rotateVect(up);
			up.normalize();

			// right vector
			core::vector3df right = up.crossProduct(look);
			up = look.crossProduct(right);
			up.normalize();

			// billboard matrix
			f32* matData = billboardMatrix.pointer();

			matData[0] = right.X;
			matData[1] = right.Y;
			matData[2] = right.Z;
			matData[3] = 0.0f;

			matData[4] = up.X;
			matData[5] = up.Y;
			matData[6] = up.Z;
			matData[7] = 0.0f;

			matData[8] = look.X;
			matData[9] = look.Y;
			matData[10] = look.Z;
			matData[11] = 0.0f;

			matData[12] = 0.0f;
			matData[13] = 0.0f;
			matData[14] = 0.0f;
			matData[15] = 1.0f;
		}

		if (m_is3DBillboard == true && camera->getProjectionType() != CCamera::OrthoUI)
		{
			// rotation canvas to billboard
			world = billboardMatrix;

			// scale canvas
			core::matrix4 scale;
			scale.setScale(m_root->getScale());
			world *= scale;

			// move to canvas position
			world.setTranslation(m_root->getPosition());
		}
		else
		{
			// world is relative of root
			world = m_root->getRelativeTransform();
		}

		core::array<CGUIElement*> visits;
		visits.push_back(m_root);

		CGUIElement* result = NULL;

		while (visits.size() > 0)
		{
			CGUIElement* gui = visits.getLast();
			visits.erase(visits.size() - 1);

			core::matrix4 worldElementTransform;
			if (gui == m_root)
				worldElementTransform = world;
			else
				worldElementTransform = world * gui->getAbsoluteTransform();

			const core::rectf& r = gui->getRect();

			core::vector3df p[4];
			core::vector3df p2d[4];

			p[0].set(r.UpperLeftCorner.X, r.UpperLeftCorner.Y, 0.0f);
			p[1].set(r.LowerRightCorner.X, r.UpperLeftCorner.Y, 0.0f);
			p[2].set(r.UpperLeftCorner.X, r.LowerRightCorner.Y, 0.0f);
			p[3].set(r.LowerRightCorner.X, r.LowerRightCorner.Y, 0.0f);

			for (int i = 0; i < 4; i++)
			{
				// get real 3d position
				worldElementTransform.transformVect(p[i]);

				// project to 2d screen
				CProjective::getScreenCoordinatesFrom3DPosition(camera, p[i], p2d[i].X, p2d[i].Y, viewport.getWidth(), viewport.getHeight());
				p2d[i].Z = 0.0f;
			}

			// hit test
			core::triangle3df t1(p2d[0], p2d[1], p2d[2]);
			core::triangle3df t2(p2d[2], p2d[1], p2d[3]);
			core::vector3df mousePos(x, y, 0.0f);

			bool hit = false;
			if (t1.isPointInside(mousePos) == true || t2.isPointInside(mousePos) == true)
				hit = true;

			if (hit)
			{
				result = gui;

				// add child to test child
				visits.clear();
				std::vector<CGUIElement*>& childs = gui->getChilds();
				for (CGUIElement* e : childs)
				{
					if (e->isVisible())
						visits.push_back(e);
				}
			}
		}

		return result;
	}

	void CCanvas::removeAllElements()
	{
		m_root->removeAllChilds();
	}

	void CCanvas::applyGUIScale(float widthOrHeight)
	{
		applyGUIScale(widthOrHeight, CGraphics2D::getInstance()->getScreenSize());
	}

	void CCanvas::applyGUIScale(float widthOrHeight, const core::dimension2du& outputSize)
	{
		if (m_defaultRect.getWidth() <= 0.0f || m_defaultRect.getHeight() <= 0.0f ||
			outputSize.Width == 0 || outputSize.Height == 0)
			return;

		float s = core::clamp(widthOrHeight, 0.0f, 1.0f);
		m_scaleGUI = s;
		m_haveScaleGUI = true;

		float screenW = (float)outputSize.Width;
		float screenH = (float)outputSize.Height;

		float sw = screenW / m_defaultRect.getWidth();
		float sh = screenH / m_defaultRect.getHeight();

		float scale = sw + (sh - sw) * s;
		float w = screenW / scale;
		float h = screenH / scale;

		// apply new rect
		core::rectf r = m_root->getRect();
		r.LowerRightCorner.X = r.UpperLeftCorner.X + w;
		r.LowerRightCorner.Y = r.UpperLeftCorner.Y + h;
		m_root->setRect(r);

		// apply new scale
		m_root->setScale(core::vector3df(scale, scale, 1.0f));
		updateEntities();
	}

	void CCanvas::resetGUIScale()
	{
		m_haveScaleGUI = false;

		CGraphics2D* g = CGraphics2D::getInstance();
		float w = (float)g->getScreenSize().Width;
		float h = (float)g->getScreenSize().Height;
		m_rect = core::rectf(0.0f, 0.0f, w, h);
		m_root->setRect(m_rect);
		m_root->setScale(core::vector3df(1.0f, 1.0f, 1.0f));
		updateEntities();
	}

	const core::vector3df& CCanvas::getRootScale()
	{
		return m_root->getScale();
	}

	/*
	* Element constructor
	*/

	CGUIElement* CCanvas::createElement()
	{
		CGUIElement* element = new CGUIElement(this, m_root, m_rect);
		return element;
	}

	CGUIElement* CCanvas::createElement(const core::rectf& r)
	{
		CGUIElement* element = new CGUIElement(this, m_root, r);
		return element;
	}

	CGUIElement* CCanvas::createElement(CGUIElement* e, const core::rectf& r)
	{
		CGUIElement* element = new CGUIElement(this, e, r);
		return element;
	}

	/*
	* Image constructor
	*/

	CGUIImage* CCanvas::createImage()
	{
		CGUIImage* element = new CGUIImage(this, m_root, m_rect);
		return element;
	}

	CGUIImage* CCanvas::createImage(const core::rectf& r)
	{
		CGUIImage* element = new CGUIImage(this, m_root, r);
		return element;
	}

	CGUIImage* CCanvas::createImage(CGUIElement* e, const core::rectf& r)
	{
		CGUIImage* element = new CGUIImage(this, e, r);
		return element;
	}

	/*
	* Text constructor
	*/

	CGUIText* CCanvas::createText(IFont* font)
	{
		CGUIText* element = new CGUIText(this, m_root, m_rect, font);
		return element;
	}

	CGUIText* CCanvas::createText(const core::rectf& r, IFont* font)
	{
		CGUIText* element = new CGUIText(this, m_root, r, font);
		return element;
	}

	CGUIText* CCanvas::createText(CGUIElement* e, IFont* font)
	{
		CGUIText* element = new CGUIText(this, e, e->getRect(), font);
		return element;
	}

	CGUIText* CCanvas::createText(CGUIElement* e, const core::rectf& r, IFont* font)
	{
		CGUIText* element = new CGUIText(this, e, r, font);
		return element;
	}

	/*
	* Sprite constructor
	*/

	CGUISprite* CCanvas::createSprite(SFrame* frame)
	{
		CGUISprite* element = new CGUISprite(this, m_root, m_rect, frame);
		return element;
	}

	CGUISprite* CCanvas::createSprite(const core::rectf& r, SFrame* frame)
	{
		CGUISprite* element = new CGUISprite(this, m_root, r, frame);
		return element;
	}

	CGUISprite* CCanvas::createSprite(CGUIElement* e, SFrame* frame)
	{
		CGUISprite* element = new CGUISprite(this, e, e->getRect(), frame);
		return element;
	}

	CGUISprite* CCanvas::createSprite(CGUIElement* e, const core::rectf& r, SFrame* frame)
	{
		CGUISprite* element = new CGUISprite(this, e, r, frame);
		return element;
	}

	/*
	* Mask constructor
	*/

	CGUIMask* CCanvas::createMask(const core::rectf& r)
	{
		CGUIMask* element = new CGUIMask(this, m_root, r);
		return element;
	}

	CGUIMask* CCanvas::createMask(CGUIElement* e, const core::rectf& r)
	{
		CGUIMask* element = new CGUIMask(this, e, r);
		return element;
	}

	/*
	* Rect constructor
	*/

	CGUIRect* CCanvas::createRect(const video::SColor& c)
	{
		CGUIRect* element = new CGUIRect(this, m_root, m_rect);
		element->setColor(c);
		return element;
	}

	CGUIRect* CCanvas::createRect(const core::rectf& r, const video::SColor& c)
	{
		CGUIRect* element = new CGUIRect(this, m_root, r);
		element->setColor(c);
		return element;
	}

	CGUIRect* CCanvas::createRect(CGUIElement* e, const core::rectf& r, const video::SColor& c)
	{
		CGUIRect* element = new CGUIRect(this, e, r);
		element->setColor(c);
		return element;
	}

	/*
	* Elipse constructor
	*/

	CGUIElipse* CCanvas::createElipse(const video::SColor& c)
	{
		CGUIElipse* element = new CGUIElipse(this, m_root, m_rect);
		element->setColor(c);
		return element;
	}

	CGUIElipse* CCanvas::createElipse(const core::rectf& r, const video::SColor& c)
	{
		CGUIElipse* element = new CGUIElipse(this, m_root, r);
		element->setColor(c);
		return element;
	}

	CGUIElipse* CCanvas::createElipse(CGUIElement* e, const core::rectf& r, const video::SColor& c)
	{
		CGUIElipse* element = new CGUIElipse(this, e, r);
		element->setColor(c);
		return element;
	}

	/*
	* Layout constructor
	*/

	CGUILayout* CCanvas::createLayout()
	{
		CGUILayout* element = new CGUILayout(this, m_root, m_rect);
		return element;
	}

	CGUILayout* CCanvas::createLayout(const core::rectf& r)
	{
		CGUILayout* element = new CGUILayout(this, m_root, r);
		return element;
	}

	CGUILayout* CCanvas::createLayout(CGUIElement* e, const core::rectf& r)
	{
		CGUILayout* element = new CGUILayout(this, e, r);
		return element;
	}

	/*
	* Custom Size Sprite constructor
	*/

	CGUIFitSprite* CCanvas::createFitSprite(SFrame* frame)
	{
		CGUIFitSprite* element = new CGUIFitSprite(this, m_root, m_rect, frame);
		return element;
	}

	CGUIFitSprite* CCanvas::createFitSprite(const core::rectf& r, SFrame* frame)
	{
		CGUIFitSprite* element = new CGUIFitSprite(this, m_root, r, frame);
		return element;
	}

	CGUIFitSprite* CCanvas::createFitSprite(CGUIElement* e, SFrame* frame)
	{
		CGUIFitSprite* element = new CGUIFitSprite(this, e, e->getRect(), frame);
		return element;
	}

	CGUIFitSprite* CCanvas::createFitSprite(CGUIElement* e, const core::rectf& r, SFrame* frame)
	{
		CGUIFitSprite* element = new CGUIFitSprite(this, e, r, frame);
		return element;
	}

	CGUIElement* CCanvas::createNullElement(CGUIElement* parent, const char* type)
	{
		std::wstring wtype = CStringImp::convertUTF8ToUnicode(type);
		return createNullElement(parent, wtype.c_str());
	}

	CGUIElement* CCanvas::createNullElement(CGUIElement* parent, const wchar_t* type)
	{
		std::wstring typeName = type;

		CGUIElement* element = NULL;
		core::rectf nullRect;
		SColor nullColor;

		if (typeName == L"CGUIElement")
			element = createElement(parent, nullRect);
		else if (typeName == L"CGUIImage")
			element = createImage(parent, nullRect);
		else if (typeName == L"CGUIMask")
			element = createMask(parent, nullRect);
		else if (typeName == L"CGUIRect")
			element = createRect(parent, nullRect, nullColor);
		else if (typeName == L"CGUISprite")
			element = createSprite(parent, nullRect, NULL);
		else if (typeName == L"CGUIText")
			element = createText(parent, nullRect, NULL);
		else if (typeName == L"CGUILayout")
			element = createLayout(parent, nullRect);
		else if (typeName == L"CGUIFitSprite")
			element = createFitSprite(parent, nullRect, NULL);
		else if (typeName == L"CGUIElipse")
			element = createElipse(parent, nullRect, NULL);
		else if (typeName != L"Childs")
		{
			char log[512];
			sprintf(log, "[CCanvas] createNullElement can't create element: %s", CStringImp::convertUnicodeToUTF8(typeName.c_str()).c_str());
			os::Printer::log(log);
		}

		return element;
	}

	CGUIElement* CCanvas::getGUIByID(const char* id)
	{
		std::queue<CGUIElement*> queue;
		queue.push(m_root);

		while (queue.size() > 0)
		{
			CGUIElement* gui = queue.front();
			queue.pop();

			if (CStringImp::comp(gui->getID(), id) == 0)
			{
				return gui;
			}

			std::vector<CGUIElement*>& childs = gui->getChilds();
			for (CGUIElement* e : childs)
			{
				queue.push(e);
			}
		}

		return NULL;
	}

	CGUIElement* CCanvas::getGUIByPath(const char* path)
	{
		if (m_root->getChilds().size() == 0)
			return NULL;

		return getGUIByPath(m_root, path);
	}

	CGUIElement* CCanvas::getGUIByPath(CGUIElement* search, const char* path)
	{
		CGUIElement* ret = search;

		std::vector<std::string> splitPath;
		CStringImp::splitString(path, "\\/", splitPath);

		while (splitPath.size() > 0)
		{
			const char* currentGUI = splitPath[0].c_str();
			bool found = false;

			std::vector<CGUIElement*>& childs = ret->getChilds();

			for (CGUIElement* gui : childs)
			{
				if (CStringImp::comp(gui->getName(), currentGUI) == 0)
				{
					ret = gui;
					found = true;
					break;
				}
			}

			if (!found)
			{
				ret = NULL;
				break;
			}

			splitPath.erase(splitPath.begin());
		}

		return ret;
	}

	CGUIElement* CCanvas::searchGUI(const char* name)
	{
		if (m_root->getChilds().size() == 0)
			return NULL;

		return searchGUI(m_root, name);
	}

	CGUIElement* CCanvas::searchGUI(CGUIElement* search, const char* name)
	{
		std::queue<CGUIElement*> queue;
		queue.push(search);

		while (queue.size() > 0)
		{
			CGUIElement* element = queue.front();
			queue.pop();

			if (CStringImp::comp(element->getName(), name) == 0)
				return element;

			std::vector<CGUIElement*>& childs = element->getChilds();
			for (CGUIElement* gui : childs)
				queue.push(gui);
		}

		return NULL;
	}

	void CCanvas::updateLocalizedText()
	{
		if (OnLocalize == nullptr)
			return;

		std::queue<CGUIElement*> queueObjs;

		for (CGUIElement*& obj : m_root->getChilds())
			queueObjs.push(obj);

		while (queueObjs.size() != 0)
		{
			CGUIElement* obj = queueObjs.front();
			queueObjs.pop();

			CGUIText* guiText = dynamic_cast<CGUIText*>(obj);
			if (guiText)
				OnLocalize(guiText);

			for (CGUIElement*& child : obj->m_childs)
				queueObjs.push(child);
		}
	}
}
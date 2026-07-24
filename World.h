#pragma once
#include "Object.h"
#include <vector>
#include <algorithm>
//��.h�ļ�����ʵ�����������
class GameWorld {
private:
	std::vector<GameObject*> mObjects;
	GameWorld() = default;
	~GameWorld() {Clear();}
	GameWorld& operator=(const GameWorld&) = delete;
	GameWorld(const GameWorld&) = delete;
	void CleanupDestroyed() {
		auto it = mObjects.begin();
		while (it != mObjects.end()) {
			if ((*it)->IsPendingDestroy()) {
				(*it)->EndPlay();
				delete* it;
				it = mObjects.erase(it);
			}
			else { ++it; }
		}
	}
public:
	static GameWorld& Instance() {
		static GameWorld world;
		return world;
	}
	void Clear() {
		for (auto* obj : mObjects) {
			obj->EndPlay();
			delete obj;
		}
		mObjects.clear();
	}
	void AddObject(GameObject* obj) {
		if (!obj) return;
		obj->BeginPlay();
		mObjects.push_back(obj);
	}
	void Update(float deltaTime) {
		for (auto* obj : mObjects) {
			if (obj->IsActive()) {
				obj->Update(deltaTime);
			}
		}
		CleanupDestroyed();
	}
	void Render() {
		std::sort(mObjects.begin(), mObjects.end(), [](const GameObject* a, const GameObject* b) {return a->GetLayer() < b->GetLayer();});
		for (auto* obj : mObjects) {
			if (obj->IsActive()) {
				obj->Draw(0, 0);
			}
		}
	}
	//��ȡ���ж���
	const std::vector<GameObject*>& GetAllObjects()const { return mObjects; }
	int ObjectCount()const { return(int)mObjects.size(); }
};
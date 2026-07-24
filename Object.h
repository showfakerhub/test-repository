#pragma once
#include "Vector2.h"
#include <easyx.h>
//本.h文件旨在实现实体
class GameObject {
protected:
	Vector2 mPosition;
	Vector2 mOriginPosition;
	Vector2 mSize{ 30, 64 };
	int mLayer = 0;
	bool mActive = true;
public:
	GameObject(float x, float y) : mPosition(x, y), mOriginPosition(x, y) {}
	virtual ~GameObject() = default;
	virtual void BeginPlay() {}
	virtual void Update(float dt) {}
	virtual void Draw(int camX, int camY) = 0;
	virtual void EndPlay() {}
	//获得位置
	Vector2 GetPosition() const { return mPosition; }
	void SetPosition(const Vector2& pos) { mPosition = pos; }
	void SetPosition(float x, float y) { mPosition.x = x; mPosition.y = y; }
	Vector2 GetOriginPosition() const { return mOriginPosition; }
	//设置碰撞箱大小
	Vector2 GetSize() const { return mSize; }
	void SetSize(const Vector2& size) { mSize = size; }
	void SetSize(float w, float h) { mSize.x = w; mSize.y = h; }
	//是否活动
	bool IsActive() const { return mActive; }
	void SetActive(bool active) { mActive = active; }
	void Destroy() {mActive = false; }
	bool IsPendingDestroy() const { return !mActive; }
	int GetLayer() const { return mLayer; }
	RECT GetWorldRect() const {
		return{
			(long)(mPosition.x - mSize.x * 0.5f),
			(long)(mPosition.y - mSize.y * 0.5f),
			(long)(mPosition.x + mSize.x * 0.5f),
			(long)(mPosition.y + mSize.y * 0.5f)
		};
	}
};
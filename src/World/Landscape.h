#pragma once

class LandscapeClass : public IRenderable
{
public:
	void Update(class Map& map);
	void Draw(const Camera3d &camera);
protected:
	virtual void Render();
};

// Singleton!
extern LandscapeClass Landscape;
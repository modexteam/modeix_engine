#pragma once

// Elements: 0 - bright pass, 1 - horizontal blur, 2 - vertical blur, 3 - final combine
class CBlender_R11Post : public IBlender
{
public:
	virtual LPCSTR	getComment() { return "INTERNAL: R1.1 post process"; }
	virtual BOOL	canBeDetailed() { return FALSE; }
	virtual BOOL	canBeLMAPped() { return FALSE; }

	virtual void	Compile(CBlender_Compile& C);

	CBlender_R11Post();
	virtual ~CBlender_R11Post();
};

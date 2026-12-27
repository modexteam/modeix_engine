#include "stdafx.h"
#include "blender_post.h"

CBlender_R11Post::CBlender_R11Post()
{
	description.CLS = 0;
}

CBlender_R11Post::~CBlender_R11Post() = default;

static void r11_sampler(CBlender_Compile& C, LPCSTR name, LPCSTR texture)
{
	C.r_Sampler(name, texture, false, D3DTADDRESS_CLAMP, D3DTEXF_LINEAR, D3DTEXF_NONE, D3DTEXF_LINEAR);
}

void CBlender_R11Post::Compile(CBlender_Compile& C)
{
	IBlender::Compile(C);

	switch (C.iElement)
	{
	case 0:
		C.r_Pass("post_screen", "post_bright", false, FALSE, FALSE);
		r11_sampler(C, "s_image", "$user$rendertarget");
		C.r_End();
		break;
	case 1:
		C.r_Pass("post_screen", "post_blur", false, FALSE, FALSE);
		r11_sampler(C, "s_image", "$user$r11_bloom_a");
		C.r_End();
		break;
	case 2:
		C.r_Pass("post_screen", "post_blur", false, FALSE, FALSE);
		r11_sampler(C, "s_image", "$user$r11_bloom_b");
		C.r_End();
		break;
	case 3:
    case 4:
		C.r_Pass("post_screen", C.iElement == 4 ? "post_combine_dof" : "post_combine", false, FALSE, FALSE);
		r11_sampler(C, "s_image", "$user$rendertarget");
		r11_sampler(C, "s_bloom", "$user$r11_bloom_a");
        if (C.iElement == 4)
            C.r_Sampler("s_depth", "$user$r11_dof_depth", false, D3DTADDRESS_CLAMP, D3DTEXF_POINT, D3DTEXF_NONE, D3DTEXF_POINT);
		C.r_End();
		break;
	}
}

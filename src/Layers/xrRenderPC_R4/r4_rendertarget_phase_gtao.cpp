#include "stdafx.h"

#include "r4_rendertarget.h"

void CRenderTarget::phase_gtao()
{
	GPU_EVENT(phase_gtao);

	u32 Offset = 0;
    constexpr u32 vertex_color = color_rgba(0, 0, 0, 255);

	//Calculate projection factor, to transform world radius to screen space
    const float p_scale = rt_gtao_0->dwHeight * Device.mProject._22 * 0.25f;
	FVF::TL* pv = nullptr;

	{
		GPU_EVENT(gtao_render);
		//Render the AO and view-z into new rendertarget
		u_setrt(rt_gtao_0, nullptr, nullptr, nullptr);
		RCache.set_CullMode(CULL_NONE);
		RCache.set_Stencil(FALSE);

		pv = (FVF::TL*)RCache.Vertex.Lock(3, g_combine->vb_stride, Offset);
		pv->set(-1.0, 1.0, 1.0, 1.0, vertex_color, 0.0, 0.0);
		pv++;
		pv->set(3.0, 1.0, 1.0, 1.0, vertex_color, 2.0, 0.0);
		pv++;
		pv->set(-1.0, -3.0, 1.0, 1.0, vertex_color, 0.0, 2.0);
		pv++;
		RCache.Vertex.Unlock(3, g_combine->vb_stride);

		//Go go power rangers
		RCache.set_Element(s_gtao->E[0]);
		RCache.set_c("gtao_parameters", p_scale, ps_r4_gtao_radius, 0.f, 0.f);
		RCache.set_Geometry(g_combine);
		RCache.Render(D3DPT_TRIANGLELIST, Offset, 0, 3, 0, 1);
	}

	{
		GPU_EVENT(gtao_filter);
		//Blur...
		u_setrt(rt_ssao_temp, nullptr, nullptr, nullptr);
		RCache.set_CullMode(CULL_NONE);
		RCache.set_Stencil(FALSE);

		pv = (FVF::TL*)RCache.Vertex.Lock(3, g_combine->vb_stride, Offset);
		pv->set(-1.0, 1.0, 1.0, 1.0, vertex_color, 0.0, 0.0);
		pv++;
		pv->set(3.0, 1.0, 1.0, 1.0, vertex_color, 2.0, 0.0);
		pv++;
		pv->set(-1.0, -3.0, 1.0, 1.0, vertex_color, 0.0, 2.0);
		pv++;
		RCache.Vertex.Unlock(3, g_combine->vb_stride);

		//Go go power rangers
		RCache.set_Element(s_gtao->E[1]);
        RCache.set_c("gtao_filter_params", 1.f / rt_gtao_0->dwWidth,
            1.f / rt_gtao_0->dwHeight, ps_r4_gtao_radius, ps_r4_gtao_strength);
		RCache.set_Geometry(g_combine);
		RCache.Render(D3DPT_TRIANGLELIST, Offset, 0, 3, 0, 1);
	}
}

void CRenderTarget::phase_sslr() {
	GPU_EVENT(phase_sslr);
	u32 Offset = 0;
	constexpr u32 vertex_color = color_rgba(0, 0, 0, 255);
	FVF::TL* pv = nullptr;

	{
		GPU_EVENT(sslr_render);
		//Render the AO and view-z into new rendertarget
		u_setrt(rt_sslr, rt_sslr_data, nullptr, nullptr);
		RCache.set_CullMode(CULL_NONE);

		pv = (FVF::TL*)RCache.Vertex.Lock(3, g_combine->vb_stride, Offset);
		pv->set(-1.0, 1.0, 1.0, 1.0, vertex_color, 0.0, 0.0);
		pv++;
		pv->set(3.0, 1.0, 1.0, 1.0, vertex_color, 2.0, 0.0);
		pv++;
		pv->set(-1.0, -3.0, 1.0, 1.0, vertex_color, 0.0, 2.0);
		pv++;
		RCache.Vertex.Unlock(3, g_combine->vb_stride);

		//Go go power rangers
		RCache.set_Element(s_gtao->E[2]);
		RCache.set_Geometry(g_combine);
		RCache.Render(D3DPT_TRIANGLELIST, Offset, 0, 3, 0, 1);
	}

	{
		GPU_EVENT(sslr_filter);
		u_setrt(rt_sslr_temp, nullptr, nullptr, nullptr);
		RCache.set_CullMode(CULL_NONE);

		pv = (FVF::TL*)RCache.Vertex.Lock(3, g_combine->vb_stride, Offset);
		pv->set(-1.0, 1.0, 1.0, 1.0, vertex_color, 0.0, 0.0);
		pv++;
		pv->set(3.0, 1.0, 1.0, 1.0, vertex_color, 2.0, 0.0);
		pv++;
		pv->set(-1.0, -3.0, 1.0, 1.0, vertex_color, 0.0, 2.0);
		pv++;
		RCache.Vertex.Unlock(3, g_combine->vb_stride);

		//Go go power rangers
		RCache.set_Element(s_gtao->E[3]);
		RCache.set_Geometry(g_combine);
		RCache.Render(D3DPT_TRIANGLELIST, Offset, 0, 3, 0, 1);
	}

	{
		GPU_EVENT(sslr_temporal);
		u_setrt(rt_sslr, nullptr, nullptr, nullptr);
		RCache.set_CullMode(CULL_NONE);

		pv = (FVF::TL*)RCache.Vertex.Lock(3, g_combine->vb_stride, Offset);
		pv->set(-1.0, 1.0, 1.0, 1.0, vertex_color, 0.0, 0.0);
		pv++;
		pv->set(3.0, 1.0, 1.0, 1.0, vertex_color, 2.0, 0.0);
		pv++;
		pv->set(-1.0, -3.0, 1.0, 1.0, vertex_color, 0.0, 2.0);
		pv++;
		RCache.Vertex.Unlock(3, g_combine->vb_stride);

		//Go go power rangers
		RCache.set_Element(s_gtao->E[4]);
		RCache.set_Geometry(g_combine);
		RCache.Render(D3DPT_TRIANGLELIST, Offset, 0, 3, 0, 1);
	}

	RContext->CopyResource(rt_sslr_old->pSurface, rt_sslr->pSurface);
}
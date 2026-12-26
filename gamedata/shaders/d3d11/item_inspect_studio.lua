function normal(shader, t_base, t_second, t_detail)
    shader:begin("item_inspect_studio", "item_inspect")
        :fog(false)
        :zb(true, true)
    shader:dx10texture("s_base", t_base)
    shader:dx10sampler("smp_base")
end

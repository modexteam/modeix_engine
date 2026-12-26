function normal(shader, t_base, t_second, t_detail)
    shader:begin("item_inspect_studio", "item_inspect")
        :fog(false)
        :zb(true, true)
    shader:sampler("s_base"):texture(t_base)
end

function normal(shader, t_base, t_second, t_detail)
    shader:begin("model_def_lqs", "simple")
        :fog(false)
        :zb(true, true)
    shader:sampler("s_base"):texture("$user$ui_pda"):clamp()
end

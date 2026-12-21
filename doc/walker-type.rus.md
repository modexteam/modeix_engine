# Скорость движения NPC в схеме `walker`

`walker_type` — необязательный ключ секции `[walker@...]`:

- `walk` — обычный шаг (штатное состояние `patrol`);
- `run` — бег (штатное состояние `run`);
- если ключ отсутствует, пуст или имеет неизвестное значение, сохраняется прежний выбор состояния движения. Неизвестное значение также записывается в лог.

```ini
[logic]
active = walker@1

[walker@1]
path_walk = walker_path_walker_way
path_look = walker_path_looker_way
on_info = {+walker_way_1_info_2} walker@2
walker_type = run

[walker@2]
path_walk = walker_path_walker_way_2
path_look = walker_path_looker_way_2
```

Принудительное состояние действует только во время движения по маршруту активной секции и имеет приоритет над `def_state_moving` и состоянием движения из точки маршрута (`a`). Остановки, ожидание, поворот к `path_look` и переключение схем по `on_info` не меняются. NPC не продолжает принудительно бежать после переключения на секцию без `walker_type`.

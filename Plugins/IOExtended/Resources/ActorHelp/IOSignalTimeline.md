# I/O Timeline

## English

Advance a normalized position over time and sample an optional Float Curve.

### Setup

Set Duration in seconds and optionally assign Curve. Position ranges from 0 to 1. Value equals the curve sample, or Position when Curve is empty.

### Inputs

Play moves forward from the current position. Restart returns to 0 and plays forward. Reverse moves toward 0. Stop pauses. Seek(Float) clamps to [0,1] and samples immediately, keeping the current playback direction.

### Outputs

Update follows each sample. Read Position and Value in Blueprint. Finished follows the final Update when playback reaches an endpoint. Seek alone emits Update.

### Example

Connect Switch.OnPressed → Play. On Update, have a Blueprint input read Timeline.Value and apply it to a light’s brightness. Use Finished to start the next effect.

## Русский

Двигает нормализованную позицию по времени и вычисляет значение кривой.

### Настройка

Укажите Duration в секундах и при необходимости Curve типа Float Curve. Position меняется от 0 до 1. Value равно значению кривой или Position при пустом Curve.

### Входы

Play продолжает вперёд. Restart начинает с 0. Reverse движется к 0. Stop ставит на паузу. Seek(Float) ограничивает позицию диапазоном [0,1] и сразу вычисляет значение, сохраняя направление.

### Выходы

Update срабатывает после каждого вычисления. Читайте Position и Value в Blueprint. Когда воспроизведение доходит до границы, за последним Update следует Finished. Один Seek выдаёт только Update.

### Пример

Свяжите Switch.OnPressed → Play. По Update вызовите вход Blueprint, который прочитает Timeline.Value и задаст яркость лампы. По Finished запустите следующий эффект.

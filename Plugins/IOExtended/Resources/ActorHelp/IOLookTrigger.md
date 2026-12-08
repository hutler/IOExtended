# I/O Look Trigger

## English

Detect whether at least one player inside a box is looking toward a point.

### Setup

Size the Volume box and set Cone Half Angle in degrees. Focus Actor supplies the point, or use the trigger’s origin by leaving it empty. The authority samples player views every 0.1 seconds.

### Inputs

Enable resumes sampling. Disable stops sampling. The check uses the pawn’s position and the controller’s view direction; it performs no line-of-sight raycast.

### Outputs

OnLook fires when the first player qualifies. OnLost fires when the last stops qualifying, or when Disable clears an active look.

### Example

Place the box beside a mural and set Focus Actor to the mural. Wire OnLook → narration.Trigger and OnLost → a stop-audio input.

## Русский

Определяет, смотрит ли хотя бы один игрок внутри объёма в сторону заданной точки.

### Настройка

Настройте размеры Volume и Cone Half Angle в градусах. Точкой служит Focus Actor или позиция самого триггера при пустом поле. Сервер проверяет взгляд каждые 0,1 секунды.

### Входы

Enable возобновляет проверку, Disable останавливает её. Учитываются позиция пешки и направление взгляда контроллера. Проверки препятствий лучом нет.

### Выходы

OnLook приходит, когда подходит первый игрок. OnLost приходит, когда перестаёт подходить последний или когда Disable сбрасывает активный взгляд.

### Пример

Поставьте объём у фрески и назначьте её в Focus Actor. Соедините OnLook → запуск озвучки и OnLost → остановка звука.

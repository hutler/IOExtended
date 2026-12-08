# I/O Mover

## English

Move a target linearly between a closed position and a world-space offset.

### Setup

Leave Target Actor empty to move the Mover itself, or choose a loaded actor with a Movable root. Set Offset and Duration. The first command for a new target records its current position as closed.

### Inputs

Open moves toward Closed + Offset. Close moves back. Stop pauses at the current position. Open or Close can reverse an unfinished movement.

### Outputs

Opened or Closed fires when the corresponding end is reached. A missing or immovable target produces a reason in Trace. For an external target, configure its movement replication when needed.

### Example

Assign a movable door, Offset Z = 200 and Duration = 1. Connect Relay.Then → Open and Opened → Lamp.TurnOn.

## Русский

Линейно перемещает объект между закрытой позицией и точкой со смещением в мировых координатах.

### Настройка

Оставьте Target Actor пустым для перемещения самого Mover или выберите загруженный актор с корнем Movable. Задайте Offset и Duration. Первая команда для новой цели запоминает её текущую позицию как закрытую.

### Входы

Open ведёт к закрытой позиции плюс Offset, Close возвращает назад. Stop останавливает на месте. Open и Close могут изменить направление в пути.

### Выходы

Opened или Closed срабатывает при достижении края. Отсутствующая или неподвижная цель даёт причину в Trace. Для внешней цели при необходимости включите репликацию её движения.

### Пример

Выберите подвижную дверь, Offset Z = 200 и Duration = 1. Соедините Relay.Then → Open, затем Opened → Lamp.TurnOn.

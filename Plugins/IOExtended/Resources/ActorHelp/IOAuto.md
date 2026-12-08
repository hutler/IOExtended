# I/O Auto

## English

Start a chain once when this actor enters play.

### Setup

Place one instance in the level and connect OnStart. The authority schedules it for the next timer tick after BeginPlay.

### Inputs

The actor starts automatically and exposes no input ports.

### Outputs

OnStart emits once per instance entering play. A newly spawned Auto starts its own chain.

### Example

Auto.OnStart → Timer.Start starts a repeating alarm when the level begins.

## Русский

Однократно запускает цепочку, когда экземпляр начинает игру.

### Настройка

Поставьте актор на уровень и настройте связь OnStart. На стороне authority событие назначается на следующий тик таймера после BeginPlay.

### Входы

Запуск автоматический. Входных портов у актора нет.

### Выходы

OnStart выдаёт один сигнал при запуске экземпляра. У нового созданного экземпляра будет свой запуск.

### Пример

Auto.OnStart → Timer.Start включает периодический сигнал тревоги при запуске уровня.

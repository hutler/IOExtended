# I/O Console Command

## English

Run a fixed Unreal console command authored on the placed actor.

### Setup

Set Command in Details. Available commands depend on the engine build and execution context.

### Inputs

Execute passes the configured string to the engine in this world. The connection supplies no command text.

### Outputs

Executed means Unreal handled the command. Failed means the string was empty or the engine did not handle it.

### Example

In a development map, set Command to stat fps. Wire a debug switch to Execute and inspect Executed or Failed in Trace.

## Русский

Выполняет заранее заданную консольную команду Unreal.

### Настройка

Укажите Command в Details. Доступность конкретной команды зависит от сборки движка и контекста запуска.

### Входы

Execute передаёт настроенную строку движку в текущем мире. Текст команды задаётся на акторе.

### Выходы

Executed означает, что движок обработал команду. Failed означает пустую строку или отказ движка обработать команду.

### Пример

На отладочной карте укажите stat fps. Подключите отладочный выключатель к Execute и проверьте Executed или Failed в Trace.

# I/O Data Layer

## English

Ask the world’s Data Layer Manager to change the runtime state of a layer.

### Setup

Assign the runtime Data Layer Asset in Layer. Use a world configured to manage that layer.

### Inputs

Load requests Loaded, Activate requests Activated and Unload requests Unloaded. Each input takes a signal.

### Outputs

Requested means the manager accepted the call. Failed means it could not accept it. Actual streaming and endpoint registration happen later. Follow Cell ready and Delivered in Trace for a queued I/O target.

### Example

Send Activate for the room’s layer. Watch Requested, then find the waiting lamp’s Cell ready and Delivered records when its cell becomes available.

## Русский

Запрашивает у Data Layer Manager смену состояния слоя во время игры.

### Настройка

Назначьте runtime Data Layer Asset в поле Layer. Мир должен быть настроен для работы с этим слоем.

### Входы

Load запрашивает Loaded, Activate — Activated, Unload — Unloaded. Все три входа принимают сигнал без параметра.

### Выходы

Requested означает, что менеджер принял запрос. Failed означает, что запрос не принят. Стриминг и регистрация получателя происходят позже. Для ожидающего сигнала следите за Cell ready и Delivered в Trace.

### Пример

Вызовите Activate для слоя комнаты. После Requested найдите в Trace записи Cell ready и Delivered ожидавшей лампы, когда ячейка станет доступна.

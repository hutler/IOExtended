# IOExtended

**Плагин для левел-дизайна в Unreal Engine 5.8.4.** Выключатель публикует событие, а дизайнер прямо в уровне выбирает, какие акторы получат команду. Одной строкой можно погасить двадцать ламп, второй — через 0,6 секунды открыть дверь. Связи видны в редакторе и работают в одиночной и сетевой игре.

[English](README.md) · [Руководство в PDF](docs/IOExtended-Guide-RU.pdf) · [Скачать релиз](https://github.com/hutler/IOExtended/releases/latest) · [Руководство по v0.2](docs/runtime.md) · [MIT](LICENSE)

![По нажатию E гаснут двадцать янтарных ламп. Дверь остаётся закрытой на время задержки реле в 0,6 секунды, затем поднимается. Голубая контрольная лампа продолжает гореть.](docs/media/signal-hall-relay.gif)

## Попробовать за минуту

1. Откройте `IOExtendedDemo.uproject` в UE 5.8.4 и нажмите **Play** на стартовой карте **Signal Hall**. В готовой сборке Win64 запустите `IOExtendedDemo.exe`.
2. Нажмите **E**. Двадцать янтарных ламп погаснут. Голубая контрольная лампа останется включённой. После щелчка реле дверь откроется.
3. Нажмите **F5**, затем **R**. Свет вернётся, дверь закроется. **F9** восстановит сохранённое состояние. В сетевой игре сохранением управляет хост.

| До нажатия | После E |
| --- | --- |
| ![Двадцать включённых ламп и закрытая дверь](docs/media/hall-on.png) | ![Погашенный зал, горящий контрольный индикатор и открытая дверь](docs/media/hall-off.png) |

Для установки в Blueprint-проект закройте редактор и распакуйте архив в `Plugins` рядом с `.uproject`. Проверьте путь `Plugins/IOExtended/IOExtended.uplugin`, откройте проект в UE 5.8.4 и выберите **Window → IOExtended**. [Скачать готовый плагин для Windows x64](https://github.com/hutler/IOExtended/releases/download/v0.2.0/IOExtended-0.2.0-UE5.8.4-Win64.zip)

## Собрать свою связь

1. Добавьте **IOExtended Component** в Blueprint выключателя. В **Outputs** добавьте `OnPressed`. При взаимодействии вызовите **Emit Output** с этим именем.
2. У лампы добавьте такой же компонент. В **Inputs** укажите `TurnOff`, а обработчик **On Input Received** свяжите с выключением света. Задайте экземплярам лампы **Target Name** равным `Hall.Lights`.
3. Выберите выключатель и откройте **Window → IOExtended → Outputs → + Add**. Укажите `OnPressed → Named group → Hall.Lights → TurnOff`. Для одной конкретной лампы выберите **Direct actor**.
4. Нажмите **Play** и активируйте выключатель. Возвращаемое значение **Emit Output** покажет, сколько получателей приняли команду к доставке.

![Панель связей IOExtended в редакторе Unreal](docs/media/connections.png)

У лампы вкладка **Inputs** ведёт к выключателю и нужной строке. **Copy**, **Paste**, **Duplicate** и **Undo** работают со строками. **Build → Map Check** найдёт неизвестные события и несовместимые входы. Журнал доставки находится в **Output Log → LogIOExtended**.

## Как устроен Signal Hall

| Источник и событие | Адрес | Вход | Значение | Задержка |
| --- | --- | --- | --- | --- |
| Switch · OnPressed | группа `Hall.Lights` | TurnOff | — | 0 |
| Switch · OnPressed | BP_HallRelay | Trigger | — | 0,6 с |
| BP_HallRelay · Then | Door | SetOpen | true | 0 |
| Switch · OnReset | группа `Hall.Lights` | TurnOn | — | 0 |
| Switch · OnReset | Door | SetOpen | false | 0 |

**I/O Relay** поставляется в runtime-модуле плагина. Перетащите его на уровень и свяжите вход `Trigger` с источником. На выходе `Then` можно задать следующие команды. В Blueprint-наследнике доступно переопределение `Trigger`. Пример лежит в `/Game/SignalHall/BP_HallRelay`.

## Что входит в v0.2

| Возможность | Где посмотреть |
| --- | --- |
| Сервер принимает запрос от владельца и рассылает игровое состояние клиентам | [Сеть и позднее подключение](docs/runtime.md#сетевая-игра) |
| SaveGame сохраняет лимиты, отложенные команды и отмеченные свойства актора | [Снимки и слоты](docs/runtime.md#сохранения) |
| Событие доходит до лампы при следующей загрузке её ячейки | [World Partition и индекс](docs/runtime.md#world-partition) |
| Проверка в редакторе и собранной игре | [Воспроизвести проверки](docs/runtime.md#проверки) |

Самая маленькая сцена — `/Game/Maps/SwitchLamp`, с одним выключателем и двумя лампами. В `/Game/Maps/PartitionDelivery` получатель находится в четырёх километрах от источника.

![Две инженерки у пульта управления лампами Signal Hall](docs/media/signal-engineers.png)

IOExtended разработан как самостоятельный плагин. На рабочий процесс повлияли [ActorIO](https://github.com/HorizonGamesRoland/ActorIO) и [статья Джо Уинтергрина о системах ввода-вывода](https://www.joewintergreen.com/i-o-systems-for-level-scripting/). Оригинальный код и документация распространяются по [лицензии MIT](LICENSE). Unreal Engine предоставляется Epic Games на условиях его собственной лицензии.

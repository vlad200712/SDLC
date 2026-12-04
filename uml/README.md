# UML-диаграммы проекта AutoService (ЛР5–ЛР6)

Диаграммы выполнены в едином стандартизированном чёрно-белом стиле (`draw.io XML`, шрифт `GOSTRUS type B` курсив, монохромная палитра `#ffffff` / `#000000`).

## Статические диаграммы UML 2.5 (ЛР6)

| Диаграмма | Исходник (`draw.io XML`) | Изображение PNG | Представление SDD | Назначение |
|---|---|---|---|---|
| Диаграмма классов | [`class.drawio`](class.drawio) | [`images/class.png`](images/class.png) | `DV-012` | Логическая структура домена `Entity` (`User`, `Vehicle`, `Order`), 5 интерфейсов, отношения композиции/агрегации, финальные статические утилиты (`{final}`) и сервисы/ViewModel `C++17` |
| Диаграмма компонентов | [`component.drawio`](component.drawio) | [`images/component.png`](images/component.png) | `DV-002` | Структурированные подсистемы `«subsystem»` (`AutoServiceClient`, `AutoServiceServer`, `AutoServiceCore`), граничные порты, делегирующие соединители, внутренние части `:Part` и интерфейсы «шар-гнездо» |
| Диаграмма развёртывания | [`deployment.drawio`](deployment.drawio) | [`images/deployment.png`](images/deployment.png) | `DV-009` | Узлы `«device»` (`Клиентское устройство`, `Сервер СТО`), среды выполнения (`Qt 6 Runtime`, `Docker Engine`), контейнеры, артефакты сборки и отношения `«manifest»` к компонентам |

## Динамические диаграммы UML 2.5 (ЛР5)

| Диаграмма | Исходник (`draw.io XML`) | Изображение PNG | Представление SDD | Назначение |
|---|---|---|---|---|
| Диаграмма вариантов использования | [`use-case.drawio`](use-case.drawio) | [`images/use-case.png`](images/use-case.png) | `DV-010` | Обзор ролей (`Клиент СТО`, `Мастер СТО`, `Администратор СТО`, `Планировщик ТО`) и прецедентов согласованного релиза AutoService v1.0 |
| Диаграмма активности | [`activity.drawio`](activity.drawio) | [`images/activity.png`](images/activity.png) | `DV-011` | Пошаговый алгоритм сценария **онлайн-бронирования слота бокса СТО** (`UC-05`) |
| Диаграмма состояний | [`state.drawio`](state.drawio) | [`images/state.png`](images/state.png) | `DV-006` | Жизненный цикл записи и обслуживания автомобиля при бронировании слота бокса СТО |
| Диаграмма последовательности | [`sequence.drawio`](sequence.drawio) | [`images/sequence.png`](images/sequence.png) | `DV-005` | Трёхэтапное взаимодействие 7 компонентов системы в сценарии **онлайн-бронирования слота бокса СТО** с маркерами завершения линий жизни (`✕`) |

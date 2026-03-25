# 🤝 Руководство для участников (Contributing)

Спасибо за интерес к проекту! Этот документ поможет вам внести свой вклад.

## 📋 Содержание

- [Как помочь](#как-помочь)
- [Правила кода](#правила-кода)
- [Процесс внесения изменений](#процесс-внесения-изменений)
- [Стиль коммитов](#стиль-коммитов)
- [Вопросы](#вопросы)

---

## 🎯 Как помочь

Вы можете внести вклад следующими способами:

### 1. Улучшение документации
- Исправление опечаток
- Добавление примеров
- Перевод на другие языки

### 2. Новые функции
- Дополнительные hook'и
- Улучшение Injector
- GUI интерфейс

### 3. Исправление багов
- Отчёт об ошибках через Issues
- Исправления через Pull Request

### 4. Примеры использования
- Новые сценарии использования
- Демо-проекты

---

## 📝 Правила кода

### Стиль кода

```cpp
// ✅ Используйте понятные имена
void InstallHook();
DWORD FindProcessId(const std::wstring& name);

// ❌ Избегайте сокращений
void IH();  // Плохо
DWORD FPID(const std::wstring& n);  // Плохо

// ✅ Добавляйте комментарии для сложной логики
// Вычисляем относительное смещение для JMP инструкции
// rel32 = target - (current + 5)
DWORD relOffset = (DWORD)((BYTE*)hookAddr - (BYTE*)funcAddr - 5);

// ❌ Не добавляйте очевидные комментарии
memcpy(dst, src, 14);  // Копируем 14 байт - лишнее!
```

### Структура файлов

```
Game/           # Исходный код игры
HookDLL/        # Код hook'ов
Injector/       # Код инжекта
docs/           # Документация
tests/          # Тесты (если добавите)
examples/       # Примеры использования
```

### Требования к коду

1. **Без предупреждений компиляции**
   ```
   /W4 /WX  ← все предупреждения как ошибки
   ```

2. **Компиляция в Debug и Release**
   ```
   Проверьте обе конфигурации!
   ```

3. **Совместимость**
   ```
   Windows 10/11, Visual Studio 2022
   ```

---

## 🔄 Процесс внесения изменений

### Шаг 1: Fork и клонирование

```bash
# Fork проекта на GitHub
# Затем клонируйте:
git clone https://github.com/YOUR_USERNAME/hook-demo.git
cd hook-demo
```

### Шаг 2: Создайте ветку

```bash
# Для новых функций:
git checkout -b feature/amazing-feature

# Для исправления багов:
git checkout -b fix/bug-fix

# Для документации:
git checkout -b docs/readme-update
```

### Шаг 3: Внесите изменения

```bash
# Редактируйте файлы
# Убедитесь что код компилируется:

msbuild TESTHOOK.sln /p:Configuration=Debug
```

### Шаг 4: Проверка

```bash
# Проверьте что всё работает:
1. Запустите Game.exe
2. Запустите Injector
3. Убедитесь что hook работает
```

### Шаг 5: Коммит

```bash
# Добавьте изменения:
git add .

# Сделайте коммит (следуйте стилю ниже):
git commit -m "feat: add amazing feature"

# Отправьте в fork:
git push origin feature/amazing-feature
```

### Шаг 6: Pull Request

1. Откройте GitHub
2. Перейдите в ваш fork
3. Нажмите "Compare & pull request"
4. Опишите изменения
5. Отправьте на review

---

## 📋 Стиль коммитов

Используем [Conventional Commits](https://www.conventionalcommits.org/)

### Формат

```
<type>(<scope>): <description>

[optional body]

[optional footer]
```

### Типы коммитов

| Тип | Описание | Пример |
|-----|----------|--------|
| `feat` | Новая функция | `feat: add toggle hook hotkey` |
| `fix` | Исправление бага | `fix: memory leak in Detour` |
| `docs` | Документация | `docs: update README examples` |
| `style` | Форматирование | `style: fix indentation` |
| `refactor` | Рефакторинг | `refactor: extract hook logic` |
| `test` | Тесты | `test: add injection tests` |
| `chore` | Вспомогательное | `chore: update .gitignore` |

### Примеры хороших коммитов

```bash
feat: add ImGui GUI for hook control

fix: crash when DLL fails to load

docs: add architecture diagram to README

refactor: simplify GetExportedFunctionAddress

chore: add Visual Studio 2022 to requirements
```

### Примеры плохих коммитов

```bash
# ❌ Слишком общий
update

# ❌ Непонятно что изменилось
fix stuff

# ❌ Без контекста
changes

# ❌ Слишком длинный
fix the bug that was causing the program to crash when the DLL 
was injected into the game process because of memory protection
```

---

## ❓ Вопросы

### Где задать вопрос?

- **GitHub Issues** — для багов и фич
- **GitHub Discussions** — для общих вопросов
- **Email** — для личных вопросов (если указан)

### Как сообщить о баге?

Создайте Issue с шаблоном:

```markdown
**Описание:**
Что произошло?

**Ожидаемое поведение:**
Что должно было произойти?

**Шаги воспроизведения:**
1. Запустить Game.exe
2. Запустить Injector
3. ...

**Окружение:**
- Windows: 10/11
- Visual Studio: 2022
- Конфигурация: Debug/Release

**Скриншоты/логи:**
[если есть]
```

### Как предложить функцию?

Создайте Issue с шаблоном:

```markdown
**Проблема:**
Какую проблему решает функция?

**Предложение:**
Что именно добавить?

**Альтернативы:**
Какие есть альтернативные решения?

**Дополнительно:**
Любая другая информация
```

---

## 🏆 Признание

Участники будут упомянуты в:
- README.md (Contributors section)
- Release notes
- Специальной секции CONTRIBUTORS.md

---

## 📄 Лицензия

Внося изменения, вы соглашаетесь с лицензией проекта (MIT).

---

<div align="center">

**Спасибо за вклад в развитие проекта! 🎉**

_Каждый contribution делает проект лучше_

</div>

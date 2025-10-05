#include <windows.h>
#include <iostream>
#include <string>
#include <sstream>

int main(int argc, char* argv[]) {
    // Проверяем, запущен ли процесс как дочерний
    if (argc >= 2 && std::string(argv[1]) == "child") {
        // Запуск как дочерний процесс
        std::cout << "=== Дочерний процесс: Работа с унаследованным мьютексом ===" << std::endl;
        
        if (argc < 3) {
            std::cerr << "Использование: " << argv[0] << " child <handle_value>" << std::endl;
            return 1;
        }
        
        // Получаем описатель мьютекса из командной строки
        std::string handleStr = argv[2];
        uintptr_t handleValue;
        
        try {
            handleValue = std::stoull(handleStr);
        } catch (const std::exception& e) {
            std::cerr << "Ошибка парсинга описателя: " << e.what() << std::endl;
            return 1;
        }
        
        HANDLE hMutex = reinterpret_cast<HANDLE>(handleValue);
        std::cout << "Получен описатель мьютекса: " << hMutex << std::endl;
        
        // Проверяем валидность описателя
        if (hMutex == NULL || hMutex == INVALID_HANDLE_VALUE) {
            std::cerr << "Недопустимый описатель мьютекса" << std::endl;
            return 1;
        }
        
        // Демонстрация работы с унаследованным мьютексом
        std::cout << "Дочерний процесс: Попытка получить мьютекс..." << std::endl;
        
        DWORD waitResult = WaitForSingleObject(hMutex, 10000); // 10 секунд
        
        if (waitResult == WAIT_OBJECT_0) {
            std::cout << "Дочерний процесс: Успешно получен доступ к мьютексу!" << std::endl;
            
            // Имитация работы с разделяемым ресурсом
            for (int i = 1; i <= 3; i++) {
                std::cout << "Дочерний процесс: Работа с ресурсом (шаг " << i << "/3)" << std::endl;
                Sleep(1000);
            }
            
            std::cout << "Дочерний процесс: Освобождение мьютекса" << std::endl;
            if (!ReleaseMutex(hMutex)) {
                std::cerr << "Ошибка освобождения мьютекса. Код ошибки: " << GetLastError() << std::endl;
                return 1;
            }
            
            std::cout << "Дочерний процесс: Мьютекс успешно освобожден" << std::endl;
            
        } else if (waitResult == WAIT_TIMEOUT) {
            std::cout << "Дочерний процесс: Таймаут ожидания мьютекса" << std::endl;
            return 1;
        } else {
            std::cerr << "Дочерний процесс: Ошибка ожидания мьютекса. Код ошибки: " << GetLastError() << std::endl;
            return 1;
        }
        
        // Дополнительная проверка: попытка получить мьютекс еще раз
        std::cout << "Дочерний процесс: Попытка повторного получения мьютекса..." << std::endl;
        waitResult = WaitForSingleObject(hMutex, 2000);
        
        if (waitResult == WAIT_OBJECT_0) {
            std::cout << "Дочерний процесс: Повторно получен доступ к мьютексу" << std::endl;
            Sleep(1000);
            ReleaseMutex(hMutex);
            std::cout << "Дочерний процесс: Мьютекс освобожден повторно" << std::endl;
        } else {
            std::cout << "Дочерний процесс: Не удалось получить мьютекс повторно" << std::endl;
        }
        
        std::cout << "Дочерний процесс завершен успешно" << std::endl;
        return 0;
    }
    
    // Запуск как родительский процесс
    std::cout << "=== Родительский процесс: Создание мьютекса с наследованием ===" << std::endl;
    
    // 1. Создание объекта мьютекса с атрибутом наследования
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(SECURITY_ATTRIBUTES);
    sa.lpSecurityDescriptor = NULL;
    sa.bInheritHandle = TRUE;  // Разрешаем наследование описателя
    
    HANDLE hMutex = CreateMutex(&sa, FALSE, L"SharedMutex");
    if (hMutex == NULL) {
        std::cerr << "Ошибка создания мьютекса. Код ошибки: " << GetLastError() << std::endl;
        return 1;
    }
    
    std::cout << "Мьютекс создан успешно. Описатель: " << hMutex << std::endl;
    
    // 2. Получение текущего исполняемого файла для запуска дочернего процесса
    wchar_t exePath[MAX_PATH];
    DWORD pathLen = GetModuleFileNameW(NULL, exePath, MAX_PATH);
    if (pathLen == 0) {
        std::cerr << "Ошибка получения пути к исполняемому файлу" << std::endl;
        CloseHandle(hMutex);
        return 1;
    }
    
    // 3. Подготовка командной строки с описателем мьютекса
    std::wstringstream cmdLine;
    cmdLine << L"\"" << exePath << L"\" child " << reinterpret_cast<uintptr_t>(hMutex);
    
    // 4. Создание дочернего процесса с наследованием описателей
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));
    
    // Настройка наследования описателей
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    si.dwFlags |= STARTF_USESTDHANDLES;
    
    std::wstring cmdLineStr = cmdLine.str();
    std::cout << "Запуск дочернего процесса с командой: ";
    std::wcout << cmdLineStr << std::endl;
    
    BOOL success = CreateProcessW(
        NULL,                           // Имя приложения
        &cmdLineStr[0],                // Командная строка
        NULL,                          // Атрибуты безопасности процесса
        NULL,                          // Атрибуты безопасности потока
        TRUE,                          // Наследование описателей
        0,                             // Флаги создания
        NULL,                          // Блок среды
        NULL,                          // Текущий каталог
        &si,                           // Информация о запуске
        &pi                            // Информация о процессе
    );
    
    if (!success) {
        std::cerr << "Ошибка создания дочернего процесса. Код ошибки: " << GetLastError() << std::endl;
        CloseHandle(hMutex);
        return 1;
    }
    
    std::cout << "Дочерний процесс создан. PID: " << pi.dwProcessId << std::endl;
    
    // 5. Работа с мьютексом в родительском процессе
    std::cout << "Родительский процесс: Ожидание мьютекса..." << std::endl;
    DWORD waitResult = WaitForSingleObject(hMutex, 5000); // 5 секунд
    
    if (waitResult == WAIT_OBJECT_0) {
        std::cout << "Родительский процесс: Получен доступ к мьютексу" << std::endl;
        Sleep(2000); // Имитация работы
        std::cout << "Родительский процесс: Освобождение мьютекса" << std::endl;
        ReleaseMutex(hMutex);
    } else if (waitResult == WAIT_TIMEOUT) {
        std::cout << "Родительский процесс: Таймаут ожидания мьютекса" << std::endl;
    } else {
        std::cerr << "Родительский процесс: Ошибка ожидания мьютекса" << std::endl;
    }
    
    // 6. Ожидание завершения дочернего процесса
    std::cout << "Ожидание завершения дочернего процесса..." << std::endl;
    WaitForSingleObject(pi.hProcess, INFINITE);
    
    DWORD exitCode;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    std::cout << "Дочерний процесс завершен с кодом: " << exitCode << std::endl;
    
    // 7. Очистка ресурсов
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hMutex);
    
    std::cout << "Родительский процесс завершен" << std::endl;
    return 0;
}
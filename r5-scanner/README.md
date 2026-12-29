# Р5. Сигнатурный сканер

Карандасов А.А. · ИУК6-31 · вариант № 3 · C++17

## Проверка в PyCharm

Папка r5-scanner должна лежать рядом с check.py в исходном репозитории курса. В PowerShell из r5-scanner выполните

~~~powershell
python -X utf8 ..\check.py .
~~~

Скрипт сам компилирует main.cpp. В этой версии штатная проверка дала 46/46. В проверку входят методы naive и ac. Проверить КМП и сравнить все ответы с personal.out можно после сборки.

~~~powershell
foreach ($m in 'naive','ac','kmp') {
    .\solution.exe --method $m personal.in "$m.out"
    if ($LASTEXITCODE -ne 0) { throw "Ошибка запуска $m" }
    if ((Get-FileHash "$m.out").Hash -ne (Get-FileHash personal.out).Hash) { throw "Ответ $m отличается" }
    Write-Output "$m OK"
}
~~~

Если нужен только запуск без репозитория, выполните в папке r5-scanner

~~~powershell
g++ -O2 -std=c++17 -o solution.exe main.cpp
.\solution.exe --method ac personal.in result.out
~~~

Для проверки скорости одного запуска добавьте --bench. Таймеры выводятся в stderr отдельно от проверяемого результата. С ключом --series программа дополнительно делает три прогрева и семь измерений построения (только ac) и поиска. В строках build и search записываются номер пробы, число вызовов, суммарные миллисекунды, миллисекунды на вызов и накопленная контрольная сумма.

## Повторение замеров

Следующий пример запускается из r5-scanner после сборки. Генератор курса пишет непосредственно в файл, чтобы PowerShell не менял кодировку и переводы строк.

~~~powershell
foreach ($k in 50,100,200,400,800,1600) {
    python -X utf8 -c "import sys,subprocess; subprocess.run([sys.executable,'gen.py','$k','222241','--size','200000'],stdout=open('bench.in','wb'),check=True)"
    Write-Output "K=$k"
    .\solution.exe --method naive bench.in naive.out --series
    .\solution.exe --method ac bench.in ac.out --series
}
~~~

Для области пересечения измерялись также K от 1 до 16. Для КМП проведена отдельная серия с единичной сигнатурой. В PowerShell её можно повторить так

~~~powershell
foreach ($m in 8,16,32,64,128,256,512,1024) {
    $s = 'a' * ($m - 1) + 'b'
    $data = 'a' * 200000
    [IO.File]::WriteAllBytes((Join-Path $PWD 'single.in'),[Text.Encoding]::ASCII.GetBytes("SIGNATURES|$s|DATA|$data".Replace('|',[char]10)))
    Write-Output "m=$m"
    .\solution.exe --method naive single.in naive.out --series
    .\solution.exe --method kmp single.in kmp.out --series
}
~~~

Файлы measurements/samples.csv и measurements/summary.csv содержат исходные пробы и сводку. Метки personal, scan и worst обозначают персональный вход, серию с ростом K и серию с ростом длины единичной сигнатуры. Результаты для K = 230 в первых двух сериях различаются из-за размера данных. Время зависит от машины и нагрузки.

## Контрольный пример

В control.in одинаковые сигнатуры aba, суффикс ba и одиночная a должны учитываться независимо. В тексте ababa есть два перекрывающихся совпадения aba и нет совпадений AB. Ответ лежит в control.out. Проверка чужого решения на этом входе не проводилась.

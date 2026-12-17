#include "stdafx.h"
#include "Error.h"
namespace Error
{
    ERROR errors[ERROR_MAX_ENTRY] =
    {
      ERROR_ENTRY(0, "Недопустимый код ошибки"),
      ERROR_ENTRY_NODEF(1),
      ERROR_ENTRY_NODEF(2),
      ERROR_ENTRY_NODEF(3),
      ERROR_ENTRY_NODEF(4),
      ERROR_ENTRY_NODEF(5),
      ERROR_ENTRY(6, "Не удалось записать журнал"),
      ERROR_ENTRY(7, "Исходный файл и журнал указывают на один файл"),
      ERROR_ENTRY(8, "Файл результата совпадает с исходным файлом или журналом"),
      ERROR_ENTRY_NODEF(9),
      ERROR_ENTRY(10, "Параметр -in должен быть задан"),
      ERROR_ENTRY(11, "Превышена длина входного параметра"),
      ERROR_ENTRY(12, "Ошибка при открытии файла с исходным кодом (-in)"),
      ERROR_ENTRY(13, "Ошибка при создании файла протокола (-log)"),
      ERROR_ENTRY(14, "Ошибка при создании файла с результатом (-out)"),
      ERROR_ENTRY(15, "Не удалось записать файл с результатом (-out)"),
      ERROR_ENTRY(16, "Недопустимый размер таблицы лексем"),
      ERROR_ENTRY(17, "Недопустимый размер таблицы идентификаторов"),
      ERROR_ENTRY_NODEF(18),
      ERROR_ENTRY(19, "Превышен допустимый размер исходного текста"),
      ERROR_ENTRY(20, "Ошибка при чтении исходного файла"),
      ERROR_ENTRY(21, "Ожидается параметр в формате -имя:<путь>"), ERROR_ENTRY(22, "Неизвестный или повторный параметр"), ERROR_ENTRY_NODEF(23), ERROR_ENTRY_NODEF(24),
      ERROR_ENTRY_NODEF(25), ERROR_ENTRY_NODEF(26), ERROR_ENTRY_NODEF(27), ERROR_ENTRY_NODEF(28), ERROR_ENTRY_NODEF(29),
      ERROR_ENTRY_NODEF10(30),
      ERROR_ENTRY_NODEF10(40),
      ERROR_ENTRY_NODEF10(50),
      ERROR_ENTRY_NODEF10(60),
      ERROR_ENTRY_NODEF10(70),
      ERROR_ENTRY_NODEF10(80),
      ERROR_ENTRY_NODEF10(90),
      ERROR_ENTRY(100, "Недопустимый символ в исходном тексте. Удалите или замените его"),
      ERROR_ENTRY(101, "Не закрыт строковый литерал. Добавьте двойную кавычку до конца строки"),
      ERROR_ENTRY(102, "Не закрыт символьный литерал. Добавьте одинарную кавычку до конца строки"),
      ERROR_ENTRY(103, "Символьный литерал должен содержать ровно один символ"),
      ERROR_ENTRY(104, "Пустой символьный литерал. Укажите один символ между кавычками"),
      ERROR_ENTRY(105, "Недопустимая запись шестнадцатеричного литерала. После 0x укажите цифры 0–9 или A–F"),
      ERROR_ENTRY(106, "Недопустимая запись двоичного литерала. После 0b укажите цифры 0 или 1"),
      ERROR_ENTRY(107, "Длина идентификатора превышает 12 символов. Сократите имя"),
      ERROR_ENTRY(108, "Недопустимая лексема. Проверьте написание, для неравенства используйте !="),
      ERROR_ENTRY(109, "Недопустимая запись целого литерала. Проверьте цифры и разделители"),
      ERROR_ENTRY(110, "Знак типа должен стоять сразу после имени"),
      ERROR_ENTRY(111, "Целый литерал вне диапазона от -32768 до 32767"),
      ERROR_ENTRY(112, "Строковый литерал длиннее 255 байт. Сократите строку"),
      ERROR_ENTRY(113, "Недопустимый управляющий символ. Удалите его или поставьте пробел"),
      ERROR_ENTRY(114, "Недопустимое основание. Используйте число без префикса, 0x или 0b"),
      ERROR_ENTRY(115, "Имя начинается с цифры. Начните имя со строчной латинской буквы"),
      ERROR_ENTRY(116, "Недопустимое имя. Начните с a–z, дальше используйте a–z, 0–9 и _"),
      ERROR_ENTRY(117, "Ключевое слово использовано как имя. Выберите другое имя"),
      ERROR_ENTRY(118, "Недопустимая последовательность знаков операций. Исправьте оператор"),
      ERROR_ENTRY(119, "Переполнена таблица лексем. Уменьшите число лексем в программе"),
      ERROR_ENTRY(120, "Переполнена таблица идентификаторов. Сократите число объявлений или литералов"),
      ERROR_ENTRY_NODEF(121), ERROR_ENTRY_NODEF(122), ERROR_ENTRY_NODEF(123), ERROR_ENTRY_NODEF(124),
      ERROR_ENTRY_NODEF(125), ERROR_ENTRY_NODEF(126), ERROR_ENTRY_NODEF(127), ERROR_ENTRY_NODEF(128),
      ERROR_ENTRY_NODEF(129),
      ERROR_ENTRY_NODEF10(130),
      ERROR_ENTRY_NODEF10(140),
      ERROR_ENTRY_NODEF10(150),
      ERROR_ENTRY_NODEF10(160),
      ERROR_ENTRY_NODEF10(170),
      ERROR_ENTRY_NODEF10(180),
      ERROR_ENTRY_NODEF10(190),
      ERROR_ENTRY(200, "Неверная структура программы. Ожидается объявление подпрограммы fn"),
      ERROR_ENTRY(201, "В программе отсутствует точка входа fn main()"),
      ERROR_ENTRY(202, "Точка входа fn main() объявлена повторно"),
      ERROR_ENTRY(203, "После fn ожидается имя подпрограммы"),
      ERROR_ENTRY(204, "Отсутствует тело подпрограммы. Ожидается ["),
      ERROR_ENTRY(205, "После tp ожидается имя переменной"),
      ERROR_ENTRY(206, "После имени переменной ожидается знак типа #, $, ? или &"),
      ERROR_ENTRY(207, "В списке параметров ожидается имя параметра"),
      ERROR_ENTRY(208, "После имени параметра ожидается знак типа #, $, ? или &"),
      ERROR_ENTRY(209, "После параметра ожидается запятая или закрывающая скобка )"),
      ERROR_ENTRY(210, "Неверный заголовок подпрограммы. Ожидается ( или допустимый тип результата #, ? или &"),
      ERROR_ENTRY(211, "Заголовок точки входа должен иметь вид fn main()"),
      ERROR_ENTRY(212, "В блоке ожидается инструкция или закрывающая скобка ]"),
      ERROR_ENTRY(213, "Ожидается точка с запятой или допустимое продолжение объявления"),
      ERROR_ENTRY(214, "Ожидается открывающая квадратная скобка блока ["),
      ERROR_ENTRY(215, "После имени ожидается знак присваивания = или список аргументов в скобках"),
      ERROR_ENTRY(216, "Неверное выражение. Ожидается операнд; проверьте операторы и скобки"),
      ERROR_ENTRY(217, "После inp ожидается имя переменной"),
      ERROR_ENTRY(218, "Условие цикла lp должно быть заключено в круглые скобки"),
      ERROR_ENTRY(219, "После ch ожидается открывающая квадратная скобка ["),
      ERROR_ENTRY(220, "В ch ожидается ветка с условием; проверьте также закрывающую скобку ]"),
      ERROR_ENTRY(221, "Выражение выбора sw должно быть заключено в круглые скобки"),
      ERROR_ENTRY(222, "После заголовка sw ожидается открывающая квадратная скобка ["),
      ERROR_ENTRY(223, "В sw ожидается ветка с целочисленной меткой; проверьте также закрывающую скобку ]"),
      ERROR_ENTRY(224, "После метки sw ожидается запятая или двоеточие"),
      ERROR_ENTRY(225, "Ветка else должна иметь вид else: [ ... ] и быть последней и единственной"),
      ERROR_ENTRY(226, "После условия ветки ch ожидается двоеточие"),
      ERROR_ENTRY(227, "Неверный список аргументов вызова. Проверьте выражения, запятые и скобки"),
      ERROR_ENTRY(228, "В выражении ожидается закрывающая круглая скобка )"),
      ERROR_ENTRY(229, "Отсутствует закрывающая квадратная скобка блока ]"),
      ERROR_ENTRY(230, "Объявления tp допускаются только в начале тела подпрограммы"),
      ERROR_ENTRY(231, "Последней инструкцией функции должен быть ret с выражением"),
      ERROR_ENTRY(232, "В функции после ret требуется выражение"),
      ERROR_ENTRY(233, "В процедуре и в main после ret выражение недопустимо"),
      ERROR_ENTRY_NODEF(234), ERROR_ENTRY_NODEF(235), ERROR_ENTRY_NODEF(236),
      ERROR_ENTRY_NODEF(237), ERROR_ENTRY_NODEF(238), ERROR_ENTRY_NODEF(239),
      ERROR_ENTRY_NODEF10(240), ERROR_ENTRY_NODEF10(250), ERROR_ENTRY_NODEF10(260),
      ERROR_ENTRY_NODEF10(270), ERROR_ENTRY_NODEF10(280), ERROR_ENTRY_NODEF10(290),
      ERROR_ENTRY(300, "Имя не объявлено или недоступно в этой области"),
      ERROR_ENTRY(301, "Имя уже объявлено в этой области"),
      ERROR_ENTRY(302, "Имя стандартной функции зарезервировано"),
      ERROR_ENTRY(303, "Здесь требуется имя переменной или параметра"),
      ERROR_ENTRY(304, "Вызываемое имя должно обозначать функцию или процедуру"),
      ERROR_ENTRY(305, "Операция не поддерживает типы указанных операндов"),
      ERROR_ENTRY(306, "Тип значения не совпадает с типом переменной или параметра"),
      ERROR_ENTRY(307, "Тип инициализатора не совпадает с объявленным типом"),
      ERROR_ENTRY(308, "Для инициализации строки требуется строковый литерал"),
      ERROR_ENTRY(309, "Условие lp или ch должно иметь логический тип"),
      ERROR_ENTRY(310, "Выражение выбора sw должно иметь целый тип"),
      ERROR_ENTRY(311, "В sw уже есть метка с таким числовым значением"),
      ERROR_ENTRY(312, "Тип выражения ret не совпадает с типом результата функции"),
      ERROR_ENTRY(313, "Число аргументов не совпадает с числом параметров"),
      ERROR_ENTRY(314, "Тип аргумента не совпадает с типом параметра"),
      ERROR_ENTRY(315, "В выражении вызов должен возвращать значение"),
      ERROR_ENTRY(316, "Отдельная инструкция вызова должна вызывать процедуру"),
      ERROR_ENTRY(317, "Оператор inp принимает переменную типа #, $ или &"),
      ERROR_ENTRY(318, "Подпрограмма может иметь не более восьми параметров"),
      ERROR_ENTRY(319, "Строковый литерал содержит нулевой байт"),
      ERROR_ENTRY(320, "Деление на нулевой литерал"),
      ERROR_ENTRY_NODEF(321), ERROR_ENTRY_NODEF(322), ERROR_ENTRY_NODEF(323),
      ERROR_ENTRY_NODEF(324), ERROR_ENTRY_NODEF(325), ERROR_ENTRY_NODEF(326),
      ERROR_ENTRY_NODEF(327), ERROR_ENTRY_NODEF(328), ERROR_ENTRY_NODEF(329),
      ERROR_ENTRY_NODEF10(330),
      ERROR_ENTRY_NODEF10(340),
      ERROR_ENTRY_NODEF10(350),
      ERROR_ENTRY_NODEF10(360),
      ERROR_ENTRY_NODEF10(370),
      ERROR_ENTRY_NODEF10(380),
      ERROR_ENTRY_NODEF10(390),
      ERROR_ENTRY_NODEF100(400),
      ERROR_ENTRY_NODEF100(500),
      ERROR_ENTRY_NODEF100(600),
      ERROR_ENTRY_NODEF100(700),
      ERROR_ENTRY_NODEF100(800),
      ERROR_ENTRY_NODEF100(900)
    };

    ERROR geterror(int id)
    {
        ERROR er;
        if (id < 0 || id >= ERROR_MAX_ENTRY)
            er = errors[0];
        else
            er = errors[id];
        return er;
    }

    ERROR geterrorin(int id, int line, int col)
    {
        ERROR er;
        if (id <= 0 || id >= ERROR_MAX_ENTRY)
            er = errors[0];
        else
            er = errors[id];
        er.inext.col = col;
        er.inext.line = line;
        return er;
    }

    Stage getStage(int id)
    {
        if (id >= FIRST_LEXICAL && id < FIRST_SYNTAX)
            return Stage::Lexical;
        if (id >= FIRST_SYNTAX && id < FIRST_SEMANTIC)
            return Stage::Syntax;
        if (id >= FIRST_SEMANTIC && id <= LAST_SEMANTIC)
            return Stage::Semantic;
        return Stage::System;
    }
}

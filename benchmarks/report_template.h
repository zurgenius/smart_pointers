#pragma once

#include <string_view>

inline constexpr std::string_view report_start = R"html(<!doctype html>
<html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Сравнение умных указателей</title>
<style>
:root{color-scheme:light dark;font:16px system-ui;background:#f3f5f7;color:#17212d}
body{max-width:1150px;margin:35px auto;padding:0 20px}h1{font-size:30px}h2{font-size:23px}
section{background:white;border:1px solid #dce2e8;border-radius:12px;padding:22px;margin:24px 0}
p{line-height:1.6;max-width:100ch}small,.muted{color:#526174}label{display:inline-block;margin:8px 15px 8px 0}
select{font:inherit;padding:7px;max-width:100%}table{border-collapse:collapse;width:100%;font-size:13px}
th,td{padding:9px;text-align:right;border-bottom:1px solid #dce2e8;white-space:nowrap}
th:first-child,td:first-child{text-align:left}.scroll{overflow-x:auto}svg{width:100%;height:auto}
.note{border-left:4px solid #2984ba;padding-left:14px}.chart-label{font:14px system-ui;fill:#17212d}
@media(prefers-color-scheme:dark){:root{background:#121a22;color:#e0e8ef}section{background:#19242f;border-color:#334556}
small,.muted{color:#b1c1ce}th,td{border-color:#334556}.chart-label{fill:#e0e8ef}}
</style>
<h1>Умные и сырые указатели: время и память</h1>
<p>Измерения собственной реализации, стандартных указателей и ручного управления памятью.
Таблицы содержат все статусы; графики показывают только измеримые результаты.</p>
<p id="environment" class="muted"></p>
<section><h2>Как читать результаты</h2>
<p class="note"><b>raw_borrowed</b> — копирование адреса без учёта владельцев.
Это ориентир стоимости операции, а не эквивалент shared-владения.
<b>std_shared</b> создаётся через <code>shared_ptr(new T)</code>;
<b>std_make_shared</b> использует совместное выделение объекта и управляющего блока.</p>
<p>Один прогрев исключён из статистики. Медиана, минимум и максимум рассчитаны по повторам.
Подготовка и очистка исключены из одиночных операций, если освобождение не является частью их смысла.
<code>*_destroy</code> включает соответствующее уничтожение;
<code>*_replace</code> включает освобождение прежнего ресурса;
<code>*_roundtrip</code> — две передачи за итерацию;
<code>copy_fanout_destroy</code> — создание объекта, N копий оболочки и полная очистка.
Точное N копий указано в таблице. Пустой compiler barrier удерживает измеряемые операции;
накладные расходы цикла показаны отдельным <code>barrier_loop</code>, автоматически не вычитаются.</p>
<p><b>below_clock_resolution</b> означает, что медиана равна нулю: размер выборки слишком мал для часов.
<b>not_applicable</b> — операция отсутствует у модели. <b>batch_limit</b> — явный предел одновременно
хранимых оболочек; увеличивается параметром <code>--max-batch</code>.</p></section>
<section><h2>Время</h2>
<label>Операция <select id="time-op"></select></label><label>Количество <select id="time-size"></select></label>
<p>Вертикальная шкала отсутствует: длина полосы — наносекунды на одну итерацию или составной сценарий.</p>
<svg id="time-chart" role="img" aria-label="Сравнение времени"></svg><div id="time-table" class="scroll"></div>
</section>
<section><h2>Память</h2>
<label>Сценарий <select id="memory-op"></select></label><label>Количество <select id="memory-size"></select></label>
<label>Метрика <select id="memory-metric"><option value="peak_requested_bytes">Пик запрошенных байтов</option>
<option value="allocations">Число аллокаций</option><option value="handle_storage_bytes">Байты оболочек</option></select></label>
<p>Это отдельный запуск со счётчиком <code>new/delete</code>. Измеряются запрошенные байты,
не RSS и не служебные данные malloc. Память внешнего контейнера выделена до измерения и показана
отдельно как байты оболочек. При fanout один объект имеет <code>count × copies</code> дополнительных
владельцев. После очистки во всех успешных сценариях остаётся ноль отслеживаемых байтов.</p>
<svg id="memory-chart" role="img" aria-label="Сравнение памяти"></svg><div id="memory-table" class="scroll"></div>
</section>
<section><h2>Покрытие операций</h2><p id="coverage-size"></p><p>Все операции и модели, присутствующие в CSV.
Отсутствующая комбинация обозначена «—», а не нулём времени.</p><div id="coverage" class="scroll"></div></section>
<script type="application/json" id="measurements">)html";

inline constexpr std::string_view report_end = R"html(</script>
<script>
const data=JSON.parse(document.getElementById('measurements').textContent);
document.getElementById('environment').textContent=`Среда генерации отчёта: ${data.environment}. Отчёт: ${data.generated}.`;
const unique=(rows,key)=>[...new Set(rows.map(r=>r[key]))];
function fill(id,values){const select=document.getElementById(id);for(const value of values){
 const option=document.createElement('option');option.value=value;option.textContent=value;select.append(option)}}
function table(id,headers,rows){const node=document.getElementById(id);node.replaceChildren();
 const table=document.createElement('table'),head=table.createTHead().insertRow();
 for(const label of headers){const cell=document.createElement('th');cell.textContent=label;head.append(cell)}
 for(const values of rows){const row=table.insertRow();for(const value of values){const cell=row.insertCell();cell.textContent=value}}
 node.append(table)}
function chart(id,rows,metric){const svg=document.getElementById(id);svg.replaceChildren();
 const measured=rows.filter(r=>r.status==='ok'),maximum=Math.max(1,...measured.map(r=>Number(r[metric])));
 svg.setAttribute('viewBox',`0 0 1000 ${Math.max(45,measured.length*42)}`);
 measured.forEach((row,i)=>{const y=i*42,ns='http://www.w3.org/2000/svg';
 const label=document.createElementNS(ns,'text');label.setAttribute('x',0);label.setAttribute('y',y+25);
 label.setAttribute('class','chart-label');label.textContent=row.implementation;svg.append(label);
 const bar=document.createElementNS(ns,'rect');bar.setAttribute('x',185);bar.setAttribute('y',y+7);
 bar.setAttribute('height',27);bar.setAttribute('width',Math.max(1,Number(row[metric])/maximum*620));
 bar.setAttribute('rx',4);bar.setAttribute('fill',row.implementation.includes('std')?'#7a91ac':'#159b9a');svg.append(bar);
 const value=document.createElementNS(ns,'text');value.setAttribute('x',825);value.setAttribute('y',y+25);
 value.setAttribute('class','chart-label');value.textContent=Number(row[metric]).toLocaleString('ru-RU');svg.append(value)})}
const hasArraySize=data.timings.some(row=>'array_size' in row);
for(const kind of ['time','memory']){
 const rows=kind==='time'?data.timings:data.memory;
 fill(kind+'-op',unique(rows,'operation'));fill(kind+'-size',unique(rows,'count').sort((a,b)=>Number(a)-Number(b)));
 if(kind==='time')document.getElementById('time-op').value='create_destroy';
 const size=document.getElementById(kind+'-size');size.selectedIndex=size.options.length-1;
 const redraw=()=>{const filtered=rows.filter(r=>r.operation===document.getElementById(kind+'-op').value&&r.count===size.value);
 if(kind==='time'){chart('time-chart',filtered,'ns_per_operation');table('time-table',
 ['Модель','Повторы','Копии',...(hasArraySize?['Длина массива']:[]),'Медиана, нс','Мин., нс','Макс., нс','нс/итерацию','Статус'],
 filtered.map(r=>[r.implementation,r.repeats,r.copies,...(hasArraySize?[r.array_size??'']:[]),r.median_ns,r.min_ns,r.max_ns,r.ns_per_operation,r.status]))}
 else{chart('memory-chart',filtered,document.getElementById('memory-metric').value);table('memory-table',
 ['Модель','Размер оболочки','Байты оболочек','Аллокации','Всего запрошено','Пик, байт','После очистки','Статус'],
 filtered.map(r=>[r.implementation,r.handle_bytes,r.handle_storage_bytes,r.allocations,r.total_requested_bytes,r.peak_requested_bytes,r.live_after_cleanup,r.status]))}};
 document.getElementById(kind+'-op').onchange=redraw;size.onchange=redraw;
 if(kind==='memory')document.getElementById('memory-metric').onchange=redraw;redraw()}
const models=unique(data.timings,'implementation'),count=String(Math.max(...data.timings.map(r=>Number(r.count))));
document.getElementById('coverage-size').textContent=`Статусы при ${Number(count).toLocaleString('ru-RU')} итерациях. Для других размеров используйте выбор операции и количества выше.`;
table('coverage',['Операция',...models],unique(data.timings,'operation').map(op=>[op,...models.map(model=>
 data.timings.find(r=>r.operation===op&&r.implementation===model&&r.count===count)?.status??'—')]));
</script></html>)html";

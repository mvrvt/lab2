# Usage: gnuplot -c plot-benchmark.gp benchmark.csv [benchmark.png]
if (ARGC < 1 || ARGC > 2) {
    exit error "Usage: gnuplot -c plot-benchmark.gp benchmark.csv [benchmark.png]"
}

csv = ARG1[1:1] eq "/" ? ARG1 : "./" . ARG1
output_name = ARGC == 2 ? ARG2 : "benchmark.png"
png = output_name[1:1] eq "/" ? output_name : "./" . output_name
if (csv eq png) {
    exit error "The input CSV and the output PNG must be different files."
}

set encoding utf8
set datafile separator ","
set datafile columnheaders

stats csv using "avl_us" name "Avl" nooutput
stats csv using "hash_us" name "Hash" nooutput
stats csv using "students" name "Students" nooutput
stats csv using "repetitions" name "Runs" nooutput
if (!exists("Avl_records") || !exists("Hash_records") || \
    !exists("Students_records") || !exists("Runs_records")) {
    exit error "The CSV must contain avl_us, hash_us, students and repetitions columns."
}
if (Avl_records != 3 || Hash_records != 3 || Students_records != 3 || Runs_records != 3 || \
    Students_min != Students_max || Runs_min != Runs_max || Avl_min < 0 || Hash_min < 0) {
    exit error "Expected three timing rows from one benchmark run."
}

order_label(order) = order eq "ascending" ? "По возрастанию" : \
                     order eq "descending" ? "По убыванию" : \
                     order eq "shuffled" ? "Перемешанные" : order
peak = Avl_max > Hash_max ? Avl_max : Hash_max

set terminal pngcairo size 1200,720 font "Arial,16"
set title sprintf("Время построения гистограммы\n%.0f студентов · медиана %.0f замеров", \
                  Students_min, Runs_min)
set xlabel "Порядок входных данных"
set ylabel "Время (мкс)"
set style data histograms
set style histogram clustered gap 2
set style fill solid 1.0 noborder
set boxwidth 0.85
set yrange [0:(peak > 0 ? peak * 1.20 : 1)]
set key top center horizontal samplen 2
set grid ytics back lc rgb "#DCE2EA"
set border 3 lc rgb "#536174"
set tics nomirror
set output png

plot csv using "avl_us":xticlabels(order_label(stringcolumn("order"))) \
        title "AVL" lc rgb "#2563EB", \
     csv using "hash_us" title "Хеш-таблица" lc rgb "#0F766E"

unset output
print png

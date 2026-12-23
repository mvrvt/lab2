# Usage: gnuplot -c plot-http-benchmark.gp http-benchmark.csv [http-benchmark.png]
if (ARGC < 1 || ARGC > 2) {
    exit error "Usage: gnuplot -c plot-http-benchmark.gp http-benchmark.csv [http-benchmark.png]"
}

csv = ARG1[1:1] eq "/" ? ARG1 : "./" . ARG1
output_name = ARGC == 2 ? ARG2 : "http-benchmark.png"
png = output_name[1:1] eq "/" ? output_name : "./" . output_name
if (csv eq png) {
    exit error "The input CSV and the output PNG must be different files."
}

set encoding utf8
set datafile separator ","
set datafile columnheaders

stats csv using "avl_us" name "Avl" nooutput
stats csv using "hash_us" name "Hash" nooutput
stats csv using "requests" name "Requests" nooutput
stats csv using "endpoints" name "Endpoints" nooutput
stats csv using "repetitions" name "Runs" nooutput
if (!exists("Avl_records") || !exists("Hash_records") || !exists("Requests_records") || \
    !exists("Endpoints_records") || !exists("Runs_records")) {
    exit error "Missing HTTP benchmark columns."
}
if (Avl_records != 1 || Hash_records != 1 || Requests_records != 1 || \
    Endpoints_records != 1 || Runs_records != 1 || Avl_min < 0 || Hash_min < 0) {
    exit error "Expected one HTTP benchmark timing row."
}

peak = Avl_max > Hash_max ? Avl_max : Hash_max
set terminal pngcairo size 1200,720 font "Arial,16"
set title sprintf("Время анализа HTTP-запросов\n%.0f запросов · %.0f адресов · медиана %.0f замеров", \
                  Requests_min, Endpoints_min, Runs_min)
set ylabel "Время (мкс)"
set xlabel "Реализация словаря"
set xrange [-0.65:1.65]
set yrange [0:(peak > 0 ? peak * 1.22 : 1)]
set xtics ("AVL" 0, "Хеш-таблица" 1)
set boxwidth 0.55 absolute
set style fill solid 1.0 noborder
unset key
set grid ytics back lc rgb "#DCE2EA"
set border 3 lc rgb "#536174"
set tics nomirror
set output png

plot csv using (0):"avl_us" with boxes lc rgb "#2563EB", \
     csv using (1):"hash_us" with boxes lc rgb "#0F766E", \
     csv using (0):"avl_us":(sprintf("%.3f", column("avl_us"))) with labels offset 0,1, \
     csv using (1):"hash_us":(sprintf("%.3f", column("hash_us"))) with labels offset 0,1

unset output
print png

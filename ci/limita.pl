#!/usr/bin/perl
# ===========================================================================
# ci/limita.pl <segundos> <orden> [argumentos...]
#
# El `timeout` de GNU para cuando no hay `timeout` ni `gtimeout`: lo usa
# ci/pasa_suites.sh. Hace falta en macOS Intel desde diciembre de 2026, cuando
# Homebrew dejo de dar paquetes hechos para x86_64 y `brew install coreutils`
# empezo a compilar coreutils y OpenSSL desde las fuentes (diez minutos y
# pico solo de OpenSSL). Perl viene con macOS; coreutils, no.
#
# Lo mismo que `timeout`, en lo que importa aqui:
#   - la orden corre en su PROPIO grupo de procesos, y al agotarse el plazo se
#     manda TERM a todo el grupo -make y la suite que make haya lanzado-, y
#     KILL a los cinco segundos si alguien sigue vivo;
#   - sale con 124 si se agoto el plazo, que es lo que pasa_suites.sh mira;
#   - si no, con el codigo de la orden (128+senal si la mato una senal).
# ===========================================================================
use strict;
use warnings;

die "uso: $0 <segundos> <orden> [argumentos...]\n" if @ARGV < 2;
my $plazo = shift @ARGV;

my $hijo = fork;
die "limita.pl: fork: $!\n" unless defined $hijo;
if ($hijo == 0) {
    setpgrp(0, 0);
    { no warnings 'exec'; exec { $ARGV[0] } @ARGV; }
    print STDERR "limita.pl: no se puede ejecutar $ARGV[0]: $!\n";
    exit 127;
}

# Un Ctrl-C o un TERM al script llega tambien al grupo del hijo
for my $s (qw(INT TERM HUP)) {
    $SIG{$s} = sub { kill $s, -$hijo; };
}

my $agotado = 0;
$SIG{ALRM} = sub {
    $agotado = 1;
    kill 'TERM', -$hijo;
    for (1 .. 5) {
        sleep 1;
        last unless kill 0, -$hijo;
    }
    kill 'KILL', -$hijo;
};
alarm $plazo;

my $r;
do { $r = waitpid($hijo, 0) } while ($r == -1 && $!{EINTR});
my $estado = $?;
alarm 0;

exit 124 if $agotado;
exit 128 + ($estado & 127) if $estado & 127;
exit $estado >> 8;

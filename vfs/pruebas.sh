#!/bin/bash
cd "$(dirname "$0")"
VFS=./vfs
D=prueba.vfs
REF=ref.vfs
T=$(mktemp -d)
ok=0
fallas=0
ARCHIVOS="vacio:0 chico:5000 diez:10240 diez1:10241 mediano:51200 borde:272384 borde1:272385 grande:512000 dosmb:2097152"

resultado() {
  if [ "$1" -eq 0 ]; then
    echo "OK     $2"
    ok=$((ok+1))
  else
    echo "FALLA  $2"
    fallas=$((fallas+1))
  fi
}

mismo_hash() {
  [ "$(sha256sum < "$1")" = "$(sha256sum < "$2")" ]
}

metadatos_limpios() {
  cmp -s -n $((23*1024)) "$D" "$REF"
}

$VFS formatear -f $REF 8 > /dev/null
$VFS formatear -f $D 8 > /dev/null

for par in $ARCHIVOS; do
  n=${par%%:*}
  s=${par##*:}
  head -c $s /dev/urandom > $T/$n.bin
  $VFS copiar rv $D $T/$n.bin $n.bin > /dev/null
  $VFS copiar vr $D $n.bin $T/out_$n.bin > /dev/null
  mismo_hash $T/$n.bin $T/out_$n.bin
  resultado $? "sha256 $n ($s bytes)"
done

for par in $ARCHIVOS; do
  n=${par%%:*}
  $VFS borrar $D $n.bin > /dev/null
done
metadatos_limpios
resultado $? "disco vacio igual a uno recien formateado"

head -c 2097152 /dev/urandom > $T/c1.bin
head -c 512000 /dev/urandom > $T/c2.bin
for i in $(seq 1 30); do
  $VFS copiar rv $D $T/c1.bin x1 > /dev/null
  $VFS copiar rv $D $T/c2.bin x2 > /dev/null
  $VFS borrar $D x1 > /dev/null
  $VFS borrar $D x2 > /dev/null
done
metadatos_limpios
resultado $? "30 ciclos copiar/borrar sin fugas"

head -c 272385 /dev/urandom > $T/c3.bin
$VFS copiar rv $D $T/c2.bin g1 > /dev/null
$VFS copiar rv $D $T/c1.bin d1 > /dev/null
$VFS borrar $D g1 > /dev/null
$VFS copiar rv $D $T/c3.bin r1 > /dev/null
$VFS copiar vr $D d1 $T/o_d1 > /dev/null
$VFS copiar vr $D r1 $T/o_r1 > /dev/null
mismo_hash $T/c1.bin $T/o_d1 && mismo_hash $T/c3.bin $T/o_r1
resultado $? "reutilizacion de bloques despues de borrar"
$VFS borrar $D d1 > /dev/null
$VFS borrar $D r1 > /dev/null

$VFS copiar rv $D $T/c3.bin dup > /dev/null
$VFS copiar rv $D $T/c3.bin dup > /dev/null 2>&1
[ $? -ne 0 ]
resultado $? "rechaza nombre duplicado"
$VFS borrar $D dup > /dev/null

$VFS copiar rv $D $T/c3.bin nombre_super_ultra_mega_largo_de_mas_de_27.bin > /dev/null 2>&1
[ $? -ne 0 ]
resultado $? "rechaza nombre demasiado largo"

$VFS borrar $D noexiste > /dev/null 2>&1
[ $? -ne 0 ]
resultado $? "borrar de archivo inexistente da error"

truncate -s 8355840 $T/casi.bin
$VFS copiar rv $D $T/casi.bin casi > /dev/null 2>&1
rechazo=$?
metadatos_limpios
limpio=$?
[ $rechazo -ne 0 ] && [ $limpio -eq 0 ]
resultado $? "rechaza archivo que no cabe (datos + indices) sin dejar basura"

truncate -s 66M $T/gig.bin
$VFS copiar rv $D $T/gig.bin gig > /dev/null 2>&1
[ $? -ne 0 ]
resultado $? "rechaza archivo mayor a la capacidad de un nodo-i"

rm -rf $T $D $REF
echo
echo "Pasaron: $ok   Fallaron: $fallas"

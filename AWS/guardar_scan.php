<?php
// guardar_scan.php
// Recibe JSON por POST y lo guarda en /logs

header('Content-Type: text/plain; charset=utf-8');

// Leer cuerpo
$raw = file_get_contents('php://input');
if (!$raw || trim($raw) === '') {
    http_response_code(400);
    echo "NO_DATA";
    exit;
}

$dir = __DIR__ . '/logs';
if (!is_dir($dir)) {
    mkdir($dir, 0777, true);
    // asegurar permisos para escritura por Apache
    @chown($dir, 'www-data');
    @chgrp($dir, 'www-data');
}

$filename = $dir . '/scan_' . date('Ymd_His') . '.json';

// Guardar el JSON (agregar newline)
file_put_contents($filename, $raw . PHP_EOL, FILE_APPEND);

// Responder OK
http_response_code(200);
echo "OK";

<?php
// visualizar_scan.php
header('Content-Type: text/html; charset=utf-8');

$logDir = __DIR__ . '/logs';
$files = glob($logDir . '/scan_*.json');
rsort($files); // más nuevo primero
?>
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="utf-8">
  <title>Escáner ESP32 - Último registro</title>
  <style>
    body { font-family: Arial, sans-serif; background:#f5f5f5; margin:0; padding:20px; }
    h1,h2 { text-align:center; }
    .info { text-align:center; margin-bottom:15px; }
    table { border-collapse:collapse; width:100%; margin-bottom:30px; background:#fff;}
    th, td { border:1px solid #ddd; padding:6px 8px; font-size:13px; }
    th { background:#333; color:#fff; }
    tr:nth-child(even) { background:#f9f9f9; }
    .small { font-size:11px; color:#555; }
  </style>
  <meta http-equiv="refresh" content="10">
</head>
<body>
<h1>Escáner ESP32 - Último registro</h1>

<?php
if (!$files) {
    echo "<p class='info'>No hay archivos en la carpeta <code>logs</code>.</p>";
    exit;
}

$latestFile = $files[0];
$lines = file($latestFile, FILE_IGNORE_NEW_LINES | FILE_SKIP_EMPTY_LINES);
$lastLine = end($lines);

$data = json_decode($lastLine, true);
if (!$data) {
    echo "<p class='info'>No se pudo parsear el JSON del archivo: " . htmlspecialchars(basename($latestFile)) . "</p>";
    exit;
}

$ts_ms = isset($data['ts_ms']) ? $data['ts_ms'] : 0;
$device_id = isset($data['device_id']) ? $data['device_id'] : 'desconocido';

echo "<div class='info'>";
echo "<p><strong>Archivo:</strong> " . htmlspecialchars(basename($latestFile)) . "</p>";
echo "<p><strong>Device ID:</strong> " . htmlspecialchars($device_id) . " | <strong>ts_ms:</strong> " . htmlspecialchars($ts_ms) . "</p>";
echo "<p class='small'>Esta página se actualiza automáticamente cada 10 segundos.</p>";
echo "</div>";

// WIFI
$wifi = isset($data['wifi']) ? $data['wifi'] : [];
echo "<h2>Redes Wi-Fi detectadas (" . count($wifi) . ")</h2>";
if (count($wifi) == 0) {
    echo "<p class='info'>No se detectaron redes Wi-Fi en este escaneo.</p>";
} else {
    echo "<table>";
    echo "<tr><th>#</th><th>SSID</th><th>BSSID (MAC)</th><th>RSSI (dBm)</th><th>Distancia (m)</th><th>Canal</th><th>Enc</th></tr>";
    $i = 1;
    foreach ($wifi as $w) {
        $ssid   = isset($w['ssid']) ? $w['ssid'] : '';
        $bssid  = isset($w['bssid']) ? $w['bssid'] : '';
        $rssi   = isset($w['rssi']) ? $w['rssi'] : 0;
        $dist   = isset($w['dist_m']) ? $w['dist_m'] : 0;
        $ch     = isset($w['channel']) ? $w['channel'] : '';
        $enc    = isset($w['enc']) ? $w['enc'] : '';
        echo "<tr>";
        echo "<td>{$i}</td>";
        echo "<td>" . htmlspecialchars($ssid) . "</td>";
        echo "<td>" . htmlspecialchars($bssid) . "</td>";
        echo "<td>" . htmlspecialchars($rssi) . "</td>";
        echo "<td>" . htmlspecialchars(number_format((float)$dist,2)) . "</td>";
        echo "<td>" . htmlspecialchars($ch) . "</td>";
        echo "<td>" . htmlspecialchars($enc) . "</td>";
        echo "</tr>";
        $i++;
    }
    echo "</table>";
}

// BLE
$ble = isset($data['ble']) ? $data['ble'] : [];
echo "<h2>Dispositivos BLE detectados (" . count($ble) . ")</h2>";
if (count($ble) == 0) {
    echo "<p class='info'>No se detectaron dispositivos BLE en este escaneo.</p>";
} else {
    echo "<table>";
    echo "<tr><th>#</th><th>Nombre</th><th>MAC</th><th>RSSI (dBm)</th><th>Distancia (m)</th><th>Service UUID</th><th>Manufacturer data (HEX)</th></tr>";
    $i = 1;
    foreach ($ble as $b) {
        $name   = isset($b['name']) ? $b['name'] : '';
        $mac    = isset($b['mac']) ? $b['mac'] : '';
        $rssi   = isset($b['rssi']) ? $b['rssi'] : 0;
        $dist   = isset($b['dist_m']) ? $b['dist_m'] : 0;
        $svc    = isset($b['service_uuid']) ? $b['service_uuid'] : '';
        $manuf  = isset($b['manufacturer_data']) ? $b['manufacturer_data'] : '';
        $manufShort = (strlen($manuf) > 40) ? substr($manuf,0,40)."...": $manuf;
        echo "<tr>";
        echo "<td>{$i}</td>";
        echo "<td>" . htmlspecialchars($name) . "</td>";
        echo "<td>" . htmlspecialchars($mac) . "</td>";
        echo "<td>" . htmlspecialchars($rssi) . "</td>";
        echo "<td>" . htmlspecialchars(number_format((float)$dist,2)) . "</td>";
        echo "<td>" . htmlspecialchars($svc) . "</td>";
        echo "<td class='small'>" . htmlspecialchars($manufShort) . "</td>";
        echo "</tr>";
        $i++;
    }
    echo "</table>";
}
?>
</body>
</html>

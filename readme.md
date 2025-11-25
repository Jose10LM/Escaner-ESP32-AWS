**ESP32 Scanner**

&nbsp;

**Descripción**



Proyecto que permite al ESP32 escanear dispositivos BLE, calcular distancia aproximada usando RSSI, y enviar los datos a un servidor AWS Ubuntu mediante HTTP POST.



**Requisitos**



\- ESP32

\- Arduino IDE

\- Servidor AWS con Ubuntu

\- Apache + PHP instalados

\- Carpeta /var/www/html/logs creada con permisos



**Cómo ejecutar**



1\. En el ESP32



a. Abre el archivo .ino en Arduino IDE.

b. Configura:

&nbsp;  - Placa: ESP32 Dev Module

&nbsp;  - Puerto USB

c. Cambia los datos del WiFi:

&nbsp; const char\* ssid = "Redmi Note 14 Pro+ 5G";

&nbsp; const char\* password = "joya1410";

d. Sube el código.

e. Abre el Monitor Serial para ver los escaneos cada 30 segundos.



2\. En el servidor AWS



a. Copiar archivo:

/var/www/html/guadar\_scan.php



3\. Crear carpeta para logs:

sudo mkdir /var/www/html/logs

sudo chmod 777 /var/www/html/logs



4\. Probar en navegador (debe mostrar error controlado):

http://TU\_IP\_PUBLICA/save\_scan.php



**Visualización** 



http://TU\_IP\_PUBLICA/visualizar\_scan.php


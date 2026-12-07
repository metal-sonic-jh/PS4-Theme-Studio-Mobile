Los archivos binarios de prueba se generan localmente y no se distribuyen aquí.
Para repetir las pruebas, extrae el `sound.zip` de MIMI y ejecuta:

```bash
./audio-engine/tools/run_mimi_validation.sh /ruta/a/sound
```

Requiere GCC/G++, FFmpeg, FFprobe y `cmp` en Linux. FFmpeg se utiliza exclusivamente como referencia de validación; no forma parte del motor integrado en Android.

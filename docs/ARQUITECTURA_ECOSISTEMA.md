# Arquitectura de Signal en el ecosistema vMAR

## Proveedores y consumidores

```mermaid
flowchart TD
    INPUT["Aplicación consumidora: datos, canal, Δt y unidades"] --> SIGNAL["vMAR.Signal: buffer, FIR, convolución, FFT"]
    NUMALG["vMAR.NumAlg: dot y reducciones algebraicas"] --> SIGNAL
    SIGNAL --> FEATURES["Series procesadas y componentes espectrales"]
    FEATURES -. "consumo opcional" .-> ESTOBS["vMAR.EstObs: estimación y covarianza"]
    FEATURES -. "consumo opcional" .-> ID["vMAR.IdentSys: parámetros y validación"]
```

Las flechas punteadas representan posibles contratos de consumo futuro, no dependencias CMake declaradas por Signal-H01.

La versión C de NumAlg fijada expone la reducción real `vmar_na_dot`, pero no un tipo vector complejo C de alto nivel. Signal conserva el formato split-complex y usa esa reducción para las dos componentes de cada producto de giro de la FFT. No añade símbolos generales de álgebra compleja; si se necesitan en otras bibliotecas, la brecha pertenece a NumAlg.

## Flujo de una operación

```mermaid
flowchart TD
    CALL["Llamada con datos y workspace"] --> CHECK["Validar punteros, dimensiones, capacidades y finitud"]
    CHECK --> COMPUTE["Calcular en workspace usando NumAlg para reducciones"]
    COMPUTE --> VERIFY["Comprobar que el resultado es finito"]
    VERIFY --> COMMIT["Copiar salida completa al llamador"]
    CHECK -. "error" .-> ERROR["Estado explícito; salida intacta"]
    COMPUTE -. "error" .-> ERROR
    VERIFY -. "error" .-> ERROR
```

## Límite frente al informe de ventanas dinámicas

El informe `Informe_Generalizacion_Ventanas_Dinamicas_vMAR_v3` presenta una propuesta de adaptación local con estado finito sobre Opt y NumAlg. En Signal-H01 solo se retiene la capacidad general de almacenar y recuperar ventanas discretas. La detección de quiebres, la reoptimización de parámetros y el modo seguro no se implementan aquí. La propiedad de eventos físicos (guardas y reinicios) permanece en Hybrid; la identificación/calibración corresponde a IdentSys cuando sus prerrequisitos estén disponibles.

## Fuente rectora

Plan Maestro, MP-F8 / Signal / SPEC-13 y mapa D05; Directiva de escalabilidad funcional, §2 (H10) y §11 (relación de Signal con NumAlg y modelos de señales). La propuesta no modifica las responsabilidades de los proveedores ni crea dependencias obligatorias futuras.

using System;
using UnityEngine;

[DefaultExecutionOrder(10)]
[RequireComponent(typeof(ControlDeVuelo))]
public sealed class AlabeoDelPucara : MonoBehaviour
{
    [Serializable]
    private sealed class Pose
    {
        public Sprite dibujo;
        public float alturaVisible;
        public Vector2 bujeCercano;
        public Vector2 bujeLejano;
    }

    [SerializeField] private Transform anclajes;
    [SerializeField] private SpriteRenderer fuselaje;
    [SerializeField] private Transform heliceCercana;
    [SerializeField] private Transform heliceLejana;
    [SerializeField] private Pose normal;
    [SerializeField] private Pose perfil;
    [SerializeField] private Pose dorsal;
    [SerializeField] private Pose ventral;

    private const float AlturaDeLaNariz = -0.18f;
    private ControlDeVuelo vuelo;
    private Pose actual;
    private SpriteRenderer imagenHeliceLejana;
    private bool regreso;
    private bool estabaEnVuelo;
    private float grados;
    private float velocidadDeAlabeo;
    private float tiempoSinGirar;

    private void Awake()
    {
        vuelo = GetComponent<ControlDeVuelo>();
        imagenHeliceLejana = heliceLejana.GetComponent<SpriteRenderer>();
        Reiniciar();
    }

    private void Reiniciar()
    {
        regreso = vuelo.DireccionDeVuelo.x < 0f;
        grados = regreso ? 180f : 0f;
        velocidadDeAlabeo = 0f;
        tiempoSinGirar = 0f;
        estabaEnVuelo = true;
        actual = normal;
        MostrarActitud();
    }

    private void LateUpdate()
    {
        if (!vuelo.EnVuelo)
        {
            estabaEnVuelo = false;
            return;
        }
        if (!estabaEnVuelo)
            Reiniciar();

        float mando = vuelo.MandoDeGiro;
        tiempoSinGirar = Mathf.Abs(mando) < 0.12f ? tiempoSinGirar + Time.deltaTime : 0f;
        // Durante un rizo sostenido el avión pasa invertido por el punto más alto.
        if (tiempoSinGirar > 0.14f && Mathf.Abs(vuelo.DireccionDeVuelo.x) > 0.55f)
            regreso = vuelo.DireccionDeVuelo.x < 0f;

        Vector3 lugar = transform.position;
        float aire = (Mathf.PerlinNoise(12.7f + lugar.x * 0.18f, 8.4f + lugar.y * 0.12f) - 0.5f) * 19f;
        float incidencia = Vector2.SignedAngle(vuelo.VelocidadDeVuelo, vuelo.DireccionDeVuelo);
        float empuje = Mathf.Clamp((vuelo.FactorDeAvance - 1f) * 75f, -38f, 38f);
        float inclinacion = mando * 76f + Mathf.Clamp(incidencia * 0.6f, -14f, 14f)
            + aire - empuje * (1f - Mathf.Abs(mando));
        float destino = regreso ? 180f - inclinacion : inclinacion;
        grados = Mathf.SmoothDampAngle(grados, destino, ref velocidadDeAlabeo, 0.15f, 320f);
        MostrarActitud();
    }

    private void MostrarActitud()
    {
        anclajes.localRotation = Quaternion.AngleAxis(grados, Vector3.right);
        float angulo = Mathf.DeltaAngle(0f, grados);
        bool invertida = Mathf.Abs(angulo) > 90f;
        float exposicion = invertida ? Mathf.Sign(angulo) * 180f - angulo : angulo;
        actual = ElegirPose(exposicion);
        bool reflejo = invertida && (actual == normal || actual == perfil);
        // Una sola silueta ocupa cada cuadro. Entre dibujos proyectamos la apertura de las alas.
        float escalaY = Mathf.Clamp(AlturaProyectada(exposicion) / actual.alturaVisible, 0.68f, 1.48f);
        float alturaNariz = AlturaDeLaNariz * Mathf.Cos(grados * Mathf.Deg2Rad);
        fuselaje.sprite = actual.dibujo;
        fuselaje.flipY = reflejo;
        fuselaje.transform.localScale = new Vector3(1f, escalaY, 1f);
        float proyeccion = reflejo ? -escalaY : escalaY;
        fuselaje.transform.localPosition = Proyectar(Vector2.zero, proyeccion, alturaNariz);
        heliceCercana.localPosition = Proyectar(actual.bujeCercano, proyeccion, alturaNariz);
        heliceLejana.localPosition = Proyectar(actual.bujeLejano, proyeccion, alturaNariz);
        imagenHeliceLejana.enabled = actual != perfil;
    }

    private Pose ElegirPose(float exposicion)
    {
        // El margen entre poses evita alternar dibujos ante pequeños cambios en el mando.
        if (exposicion > (actual == dorsal ? 23f : 30f))
            return dorsal;
        if (exposicion < (actual == ventral ? -47f : -57f))
            return ventral;
        if (exposicion < (actual == perfil ? -12f : -18f))
            return perfil;
        return normal;
    }

    private float AlturaProyectada(float angulo)
    {
        if (angulo >= 0f)
            return Mathf.Lerp(normal.alturaVisible, dorsal.alturaVisible, angulo / 76f);
        if (angulo >= -33f)
            return Mathf.Lerp(normal.alturaVisible, perfil.alturaVisible, angulo / -33f);
        return Mathf.Lerp(perfil.alturaVisible, ventral.alturaVisible, (-angulo - 33f) / 43f);
    }

    private static Vector2 Proyectar(Vector2 punto, float proyeccion, float alturaNariz)
    {
        return new Vector2(punto.x, alturaNariz + proyeccion * (punto.y - AlturaDeLaNariz));
    }
}

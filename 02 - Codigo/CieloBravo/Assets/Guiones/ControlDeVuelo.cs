using System;
using UnityEngine;
using UnityEngine.InputSystem;

[DefaultExecutionOrder(15)]
public sealed class ControlDeVuelo : MonoBehaviour
{
    [SerializeField] private SpriteRenderer fuselaje;
    [SerializeField, Min(0.1f)] private float velocidadDeCrucero = 5.2f;
    [SerializeField, Min(1f)] private float gradosPorSegundo = 97f;
    [SerializeField, Min(0.01f)] private float tiempoDeRespuesta = 0.35f;
    [SerializeField, Range(0f, 0.95f)] private float variacionDeAvance = 0.48f;

    private SpriteRenderer[] partesDelAvion;
    private Sprite poseDelContorno;
    private Vector2[] contorno;
    private InputAction movimiento;
    private float alturaInicial;
    private float empuje;
    private float rapidez;
    private float giro;
    private float sentidoHorizontal = 1f;
    private float esperaTrasElChoque;
    private bool enPerdida;

    public event Action<Vector2> ChoqueConElSuelo;
    public bool EnVuelo => esperaTrasElChoque <= 0f;
    public float FactorDeAvance => 1f + empuje * variacionDeAvance;
    public float MandoDeGiro { get; private set; }
    public Vector2 DireccionDeVuelo => transform.right;
    public Vector2 VelocidadDeVuelo { get; private set; }

    private void Awake()
    {
        partesDelAvion = GetComponentsInChildren<SpriteRenderer>();
        movimiento = InputSystem.actions.FindAction("Player/Move", throwIfNotFound: true);
        alturaInicial = transform.position.y;
        rapidez = velocidadDeCrucero;
        VelocidadDeVuelo = DireccionDeVuelo * rapidez;
    }

    private void Update()
    {
        float paso = Time.deltaTime;
        if (!EnVuelo)
        {
            esperaTrasElChoque -= paso;
            if (EnVuelo)
                Reaparecer();
            return;
        }

        Vector2 mando = movimiento.ReadValue<Vector2>();
        MandoDeGiro = mando.y;
        empuje = Mathf.MoveTowards(empuje, mando.x, paso / tiempoDeRespuesta);
        float aceleracionDeGiro = Mathf.Abs(mando.y) > 0.01f ? 225f : 480f;
        giro = Mathf.MoveTowards(giro, mando.y * gradosPorSegundo, aceleracionDeGiro * paso);

        Vector2 nariz = DireccionDeVuelo;
        if (Mathf.Abs(nariz.x) > 0.15f)
            sentidoHorizontal = Mathf.Sign(nariz.x);
        if (rapidez < velocidadDeCrucero * 0.40f && nariz.y > 0.5f)
            enPerdida = true;
        if (nariz.y < -0.20f)
            enPerdida = false;

        // Al agotarse la trepada, la nariz cae hacia el lado de entrada.
        float caidaDeNariz = enPerdida ? -sentidoHorizontal * 46f : 0f;
        transform.Rotate(0f, 0f, (giro + caidaDeNariz) * paso);
        nariz = DireccionDeVuelo;
        float aceleracion = (velocidadDeCrucero * FactorDeAvance - rapidez) * 0.48f - 3.15f * nariz.y;
        rapidez = Mathf.Clamp(rapidez + aceleracion * paso, velocidadDeCrucero * 0.24f, velocidadDeCrucero * 1.85f);
        Vector2 velocidadBuscada = nariz * rapidez;
        if (enPerdida)
            velocidadBuscada.y -= 2.6f;

        // El fuselaje cambia de actitud antes de que toda la trayectoria describa la curva.
        VelocidadDeVuelo = Vector2.Lerp(VelocidadDeVuelo, velocidadBuscada, 1f - Mathf.Exp(-4.1f * paso));
        transform.position += (Vector3)(VelocidadDeVuelo * paso);
    }

    private void LateUpdate()
    {
        if (!EnVuelo)
            return;

        Vector3 contacto = PuntoDeContactoInferior();
        if (contacto.y > TerraplenEnMovimiento.AlturaDelSuelo)
            return;

        transform.position += Vector3.up * (TerraplenEnMovimiento.AlturaDelSuelo - contacto.y);
        esperaTrasElChoque = 0.85f;
        VelocidadDeVuelo = Vector2.zero;
        MandoDeGiro = 0f;
        foreach (SpriteRenderer parte in partesDelAvion)
            parte.forceRenderingOff = true;
        ChoqueConElSuelo?.Invoke(new Vector2(contacto.x, TerraplenEnMovimiento.AlturaDelSuelo));
    }

    private Vector3 PuntoDeContactoInferior()
    {
        // El alabeo puede acercar al terreno la punta del ala antes que la nariz.
        if (fuselaje.sprite != poseDelContorno)
        {
            poseDelContorno = fuselaje.sprite;
            contorno = poseDelContorno.vertices;
        }
        Matrix4x4 alMundo = fuselaje.transform.localToWorldMatrix;
        float signo = fuselaje.flipY ? -1f : 1f;
        Vector3 inferior = new Vector3(0f, float.PositiveInfinity, 0f);
        foreach (Vector2 punto in contorno)
        {
            Vector3 vertice = alMundo.MultiplyPoint3x4(new Vector3(punto.x, signo * punto.y, 0f));
            if (vertice.y < inferior.y)
                inferior = vertice;
        }
        return inferior;
    }

    private void Reaparecer()
    {
        Vector3 posicion = transform.position;
        posicion.y = alturaInicial;
        transform.SetPositionAndRotation(posicion, Quaternion.Euler(0f, 0f, sentidoHorizontal > 0f ? 0f : 180f));
        empuje = 0f;
        giro = 0f;
        enPerdida = false;
        rapidez = velocidadDeCrucero;
        VelocidadDeVuelo = DireccionDeVuelo * rapidez;
        foreach (SpriteRenderer parte in partesDelAvion)
            parte.forceRenderingOff = false;
    }
}

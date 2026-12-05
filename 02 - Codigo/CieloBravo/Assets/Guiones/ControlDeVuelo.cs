using UnityEngine;
using UnityEngine.InputSystem;

[RequireComponent(typeof(SpriteRenderer))]
public sealed class ControlDeVuelo : MonoBehaviour
{
    [SerializeField, Min(0f)] private float velocidadDeCrucero = 3.6f;
    [SerializeField, Min(0f)] private float gradosPorSegundo = 150f;
    [SerializeField, Min(0.01f)] private float tiempoDeRespuesta = 0.35f;
    [SerializeField, Range(0f, 0.95f)] private float variacionDeAvance = 0.55f;

    private Camera camara;
    private SpriteRenderer[] partesDelAvion;
    private InputAction movimiento;
    private float empuje;

    public float FactorDeAvance => 1f + empuje * variacionDeAvance;
    public Vector2 DireccionDeVuelo => transform.right;
    public Vector2 VelocidadDeVuelo => DireccionDeVuelo * (velocidadDeCrucero * FactorDeAvance);

    private void Awake()
    {
        camara = Camera.main;
        partesDelAvion = GetComponentsInChildren<SpriteRenderer>();
        movimiento = InputSystem.actions.FindAction("Player/Move", throwIfNotFound: true);
    }

    private void Update()
    {
        Vector2 mando = movimiento.ReadValue<Vector2>();
        empuje = Mathf.MoveTowards(empuje, mando.x, Time.deltaTime / tiempoDeRespuesta);
        transform.Rotate(0f, 0f, mando.y * gradosPorSegundo * Time.deltaTime);
    }

    private void LateUpdate()
    {
        // Las hélices ya giraron. Usamos la silueta completa para limitar la altura.
        Bounds limites = partesDelAvion[0].bounds;
        for (int i = 1; i < partesDelAvion.Length; i++)
        {
            limites.Encapsulate(partesDelAvion[i].bounds);
        }

        float semialto = camara.orthographicSize;
        float techo = camara.transform.position.y + semialto;
        float suelo = camara.transform.position.y - semialto + 2f * semialto * TerraplenEnMovimiento.AlturaEnPantalla;
        Vector2 desplazamiento = VelocidadDeVuelo * Time.deltaTime;
        desplazamiento.y = Mathf.Clamp(desplazamiento.y, suelo - limites.min.y, techo - limites.max.y);
        transform.position += (Vector3)desplazamiento;
    }
}

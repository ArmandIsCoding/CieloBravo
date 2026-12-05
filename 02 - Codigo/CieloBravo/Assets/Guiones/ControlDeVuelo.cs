using UnityEngine;
using UnityEngine.InputSystem;

[RequireComponent(typeof(SpriteRenderer))]
public sealed class ControlDeVuelo : MonoBehaviour
{
    [SerializeField, Min(0f)] private float velocidad = 6f;
    [SerializeField, Min(0.01f)] private float tiempoDeRespuesta = 0.35f;
    [SerializeField, Range(0f, 0.95f)] private float variacionDeAvance = 0.55f;
    [SerializeField, Range(0f, 45f)] private float inclinacionVertical = 14f;
    [SerializeField, Range(0f, 15f)] private float inclinacionPorEmpuje = 3f;

    private Camera camara;
    private SpriteRenderer[] partesDelAvion;
    private InputAction movimiento;
    private Vector2 mandoActual;

    public float FactorDeAvance => 1f + mandoActual.x * variacionDeAvance;

    private void Awake()
    {
        camara = Camera.main;
        partesDelAvion = GetComponentsInChildren<SpriteRenderer>();
        movimiento = InputSystem.actions.FindAction("Player/Move", throwIfNotFound: true);
    }

    private void Update()
    {
        Vector2 direccion = Vector2.ClampMagnitude(movimiento.ReadValue<Vector2>(), 1f);
        mandoActual = Vector2.MoveTowards(mandoActual, direccion, Time.deltaTime / tiempoDeRespuesta);

        float inclinacion = mandoActual.y * inclinacionVertical + mandoActual.x * inclinacionPorEmpuje;
        transform.localRotation = Quaternion.Euler(0f, 0f, inclinacion);
    }

    private void LateUpdate()
    {
        // Las hélices ya cambiaron de pose y el fuselaje ya tiene su inclinación de este cuadro.
        Bounds limites = partesDelAvion[0].bounds;
        for (int i = 1; i < partesDelAvion.Length; i++)
        {
            limites.Encapsulate(partesDelAvion[i].bounds);
        }

        Vector2 desplazamiento = mandoActual * (velocidad * Time.deltaTime);
        Vector3 centro = limites.center + (Vector3)desplazamiento;

        float altoVisible = camara.orthographicSize;
        float margenX = Mathf.Max(0f, altoVisible * camara.aspect - limites.extents.x);
        float margenY = Mathf.Max(0f, altoVisible - limites.extents.y);
        Vector3 centroCamara = camara.transform.position;
        centro.x = Mathf.Clamp(centro.x, centroCamara.x - margenX, centroCamara.x + margenX);
        centro.y = Mathf.Clamp(centro.y, centroCamara.y - margenY, centroCamara.y + margenY);

        transform.position += centro - limites.center;
    }
}

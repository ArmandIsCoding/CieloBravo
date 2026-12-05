using UnityEngine;
using UnityEngine.InputSystem;

[RequireComponent(typeof(SpriteRenderer))]
public sealed class ControlDeVuelo : MonoBehaviour
{
    [SerializeField, Min(0f)] private float velocidad = 6f;

    private Camera camara;
    private SpriteRenderer imagen;
    private InputAction movimiento;

    private void Awake()
    {
        camara = Camera.main;
        imagen = GetComponent<SpriteRenderer>();
        movimiento = InputSystem.actions.FindAction("Player/Move", throwIfNotFound: true);
    }

    private void Update()
    {
        Vector2 direccion = Vector2.ClampMagnitude(movimiento.ReadValue<Vector2>(), 1f);
        Vector2 desplazamiento = direccion * (velocidad * Time.deltaTime);
        Bounds limites = imagen.bounds;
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

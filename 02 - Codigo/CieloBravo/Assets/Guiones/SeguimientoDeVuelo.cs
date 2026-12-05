using UnityEngine;

[DefaultExecutionOrder(20)]
[RequireComponent(typeof(Camera))]
public sealed class SeguimientoDeVuelo : MonoBehaviour
{
    [SerializeField] private ControlDeVuelo avion;
    [SerializeField, Range(0f, 0.8f)] private float margenHorizontal = 0.27f;
    [SerializeField, Range(0f, 0.6f)] private float margenVertical = 0.25f;

    private Camera camara;
    private float velocidadVertical;

    private void Awake()
    {
        camara = GetComponent<Camera>();
    }

    private void LateUpdate()
    {
        Vector3 posicion = avion.transform.position;
        float semialto = camara.orthographicSize;
        float margen = semialto * camara.aspect * margenHorizontal;
        Vector3 centro = transform.position;
        centro.x = Mathf.Clamp(centro.x, posicion.x - margen, posicion.x + margen);

        // A baja altura se ve el camino; en la trepada dejamos aire por delante de la nariz.
        float centroMinimo = TerraplenEnMovimiento.CentroMinimoDeCamara(semialto);
        float anticipacion = Mathf.Clamp(avion.VelocidadDeVuelo.y * 0.16f, -semialto * 0.2f, semialto * 0.2f);
        float objetivo = Mathf.Max(centroMinimo, posicion.y + anticipacion - semialto * margenVertical);
        if (Mathf.Abs(posicion.y - centro.y) > semialto)
        {
            // Al reaparecer se recupera el avión en el mismo cuadro.
            centro.y = objetivo;
            velocidadVertical = 0f;
        }
        else
        {
            centro.y = Mathf.SmoothDamp(centro.y, objetivo, ref velocidadVertical, 0.22f);
        }
        transform.position = centro;
    }
}

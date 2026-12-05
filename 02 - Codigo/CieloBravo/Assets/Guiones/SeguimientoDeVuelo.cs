using UnityEngine;

[DefaultExecutionOrder(20)]
[RequireComponent(typeof(Camera))]
public sealed class SeguimientoDeVuelo : MonoBehaviour
{
    [SerializeField] private Transform avion;
    [SerializeField, Range(0f, 0.8f)] private float margenHorizontal = 0.27f;

    private Camera camara;

    private void Awake()
    {
        camara = GetComponent<Camera>();
    }

    private void LateUpdate()
    {
        // Dentro del margen, la cámara queda quieta y se ve el recorrido del giro.
        float margen = camara.orthographicSize * camara.aspect * margenHorizontal;
        Vector3 centro = transform.position;
        centro.x = Mathf.Clamp(centro.x, avion.position.x - margen, avion.position.x + margen);
        transform.position = centro;
    }
}

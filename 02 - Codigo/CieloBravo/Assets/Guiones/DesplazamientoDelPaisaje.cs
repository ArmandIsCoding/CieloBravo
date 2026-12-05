using UnityEngine;

[DefaultExecutionOrder(40)]
[RequireComponent(typeof(SpriteRenderer))]
public sealed class DesplazamientoDelPaisaje : MonoBehaviour
{
    [SerializeField, Range(0f, 1f)] private float paralaje = 0.65f;

    private Camera camara;
    private Vector2 medidaDelDibujo;

    private void Awake()
    {
        camara = Camera.main;
        SpriteRenderer paisaje = GetComponent<SpriteRenderer>();
        medidaDelDibujo = paisaje.sprite.bounds.size;

        SpriteRenderer siguiente = new GameObject("Continuación de la quebrada").AddComponent<SpriteRenderer>();
        siguiente.sprite = paisaje.sprite;
        siguiente.sharedMaterial = paisaje.sharedMaterial;
        siguiente.sortingLayerID = paisaje.sortingLayerID;
        siguiente.sortingOrder = paisaje.sortingOrder;
        siguiente.transform.SetParent(transform, false);
        siguiente.transform.localPosition = Vector3.right * medidaDelDibujo.x;
    }

    private void LateUpdate()
    {
        float altoVisible = 2f * camara.orthographicSize;
        float anchoVisible = altoVisible * camara.aspect;
        float escala = Mathf.Max(altoVisible / medidaDelDibujo.y, anchoVisible / medidaDelDibujo.x);
        float anchoDelTramo = medidaDelDibujo.x * escala;
        Vector3 centroCamara = camara.transform.position;
        // Al regresar a la misma coordenada vuelven a verse los mismos cerros.
        float recorrido = Mathf.Repeat(centroCamara.x * paralaje, anchoDelTramo);
        transform.position = new Vector3(centroCamara.x - recorrido, centroCamara.y, transform.position.z);
        transform.localScale = new Vector3(escala, escala, 1f);
    }
}

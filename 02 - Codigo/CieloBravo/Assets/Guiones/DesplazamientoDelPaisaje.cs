using UnityEngine;

[RequireComponent(typeof(SpriteRenderer))]
public sealed class DesplazamientoDelPaisaje : MonoBehaviour
{
    [SerializeField] private ControlDeVuelo avion;
    [SerializeField, Min(0f)] private float velocidadDeCrucero = 2.2f;

    private Camera camara;
    private Vector2 medidaDelDibujo;
    private float avanceEnTramos;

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
        float distancia = velocidadDeCrucero * avion.FactorDeAvance * Time.deltaTime;
        avanceEnTramos = Mathf.Repeat(avanceEnTramos + distancia / anchoDelTramo, 1f);

        // Al completar un tramo, su copia ocupa exactamente el lugar del original.
        Vector3 centroCamara = camara.transform.position;
        transform.position = new Vector3(centroCamara.x - avanceEnTramos * anchoDelTramo, centroCamara.y, transform.position.z);
        transform.localScale = new Vector3(escala, escala, 1f);
    }
}

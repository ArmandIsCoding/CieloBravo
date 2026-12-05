using UnityEngine;

[RequireComponent(typeof(SpriteRenderer))]
public sealed class TerraplenEnMovimiento : MonoBehaviour
{
    public const float AlturaEnPantalla = 0.075f;

    [SerializeField] private ControlDeVuelo avion;
    [SerializeField, Min(0f)] private float velocidadDeCrucero = 2.7f;

    private Camera camara;
    private SpriteRenderer tierra;
    private Vector2 medidaDeLaBaldosa;
    private float fraccionRecorrida;

    public float VelocidadActual => velocidadDeCrucero * avion.FactorDeAvance;

    private void Awake()
    {
        camara = Camera.main;
        tierra = GetComponent<SpriteRenderer>();
        tierra.drawMode = SpriteDrawMode.Tiled;
        tierra.tileMode = SpriteTileMode.Continuous;
        medidaDeLaBaldosa = tierra.sprite.bounds.size;
    }

    private void LateUpdate()
    {
        float altoVisible = 2f * camara.orthographicSize;
        float altoDelCamino = altoVisible * AlturaEnPantalla;
        float escala = altoDelCamino / medidaDeLaBaldosa.y;
        float anchoDeLaBaldosa = medidaDeLaBaldosa.x * escala;
        int baldosasVisibles = Mathf.CeilToInt(altoVisible * camara.aspect / anchoDeLaBaldosa);

        // Dos baldosas de margen mantienen cubiertos los bordes durante todo el recorrido.
        Vector2 medidaDelCamino = new Vector2((baldosasVisibles + 2) * medidaDeLaBaldosa.x, medidaDeLaBaldosa.y);
        if (tierra.size != medidaDelCamino)
            tierra.size = medidaDelCamino;
        float distancia = VelocidadActual * Time.deltaTime;
        fraccionRecorrida = Mathf.Repeat(fraccionRecorrida + distancia / anchoDeLaBaldosa, 1f);

        Vector3 centro = camara.transform.position;
        float baseVisible = centro.y - camara.orthographicSize;
        transform.localScale = new Vector3(escala, escala, 1f);
        transform.position = new Vector3(centro.x - fraccionRecorrida * anchoDeLaBaldosa,
            baseVisible + altoDelCamino * 0.5f, transform.position.z);
    }
}

using UnityEngine;

[DefaultExecutionOrder(40)]
[RequireComponent(typeof(SpriteRenderer))]
public sealed class TerraplenEnMovimiento : MonoBehaviour
{
    public const float AlturaDelSuelo = -4.25f;
    public const float AlturaEnPantalla = 0.075f;

    private Camera camara;
    private SpriteRenderer tierra;
    private Vector2 medidaDeLaBaldosa;

    public static float CentroMinimoDeCamara(float semialto)
    {
        return AlturaDelSuelo + semialto * (1f - 2f * AlturaEnPantalla);
    }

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
        Vector3 centro = camara.transform.position;
        transform.localScale = new Vector3(escala, escala, 1f);
        transform.position = new Vector3(centro.x - Mathf.Repeat(centro.x, anchoDeLaBaldosa),
            AlturaDelSuelo - altoDelCamino * 0.5f, transform.position.z);
    }
}

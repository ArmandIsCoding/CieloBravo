using UnityEngine;

[DefaultExecutionOrder(40)]
[RequireComponent(typeof(SpriteRenderer))]
public sealed class DesplazamientoDelPaisaje : MonoBehaviour
{
    [SerializeField, Range(0f, 1f)] private float paralaje = 0.65f;

    private Camera camara;
    private Vector2 medidaDelDibujo;
    private Sprite cielo;
    private Sprite cimaDeLaNube;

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

        // El dibujo termina a mitad de una nube. Cerramos su silueta y prolongamos el cielo
        // con las nubes del propio paisaje, a la misma escala y con los mismos colores.
        cielo = ExtenderCielo(paisaje, "Cielo alto", 0.18f, 0.52f, 1f, -2);
        cimaDeLaNube = ExtenderCielo(paisaje, "Cima de la nube", 0f, 0.18f, 0.12f, -1);
    }

    private Sprite ExtenderCielo(SpriteRenderer paisaje, string nombre, float desdeArriba, float hastaAbajo,
        float escalaVertical, int orden)
    {
        Sprite original = paisaje.sprite;
        Rect recorte = original.rect;
        float inicio = Mathf.Round(recorte.height * desdeArriba);
        float fin = Mathf.Round(recorte.height * hastaAbajo);
        recorte.y = recorte.yMax - fin;
        recorte.height = fin - inicio;
        Sprite franja = Sprite.Create(original.texture, recorte, new Vector2(0.5f, 0.5f),
            original.pixelsPerUnit, 0, SpriteMeshType.FullRect);
        franja.name = nombre;

        SpriteRenderer nubes = new GameObject(nombre).AddComponent<SpriteRenderer>();
        nubes.transform.SetParent(transform, false);
        nubes.sprite = franja;
        nubes.sharedMaterial = paisaje.sharedMaterial;
        nubes.sortingLayerID = paisaje.sortingLayerID;
        nubes.sortingOrder = paisaje.sortingOrder + orden;
        nubes.drawMode = SpriteDrawMode.Tiled;
        nubes.tileMode = SpriteTileMode.Continuous;
        nubes.flipY = true;
        nubes.size = new Vector2(medidaDelDibujo.x * 2f, franja.bounds.size.y);
        nubes.transform.localScale = new Vector3(1f, escalaVertical, 1f);
        nubes.transform.localPosition = new Vector3(medidaDelDibujo.x * 0.5f,
            (medidaDelDibujo.y + franja.bounds.size.y * escalaVertical) * 0.5f, 0f);
        return franja;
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
        float desnivel = Mathf.Max(0f, centroCamara.y - TerraplenEnMovimiento.CentroMinimoDeCamara(camara.orthographicSize));
        float limiteDelHorizonte = altoVisible * 0.3f;
        float descensoDelHorizonte = limiteDelHorizonte * desnivel * paralaje / (limiteDelHorizonte + desnivel * paralaje);
        transform.position = new Vector3(centroCamara.x - recorrido, centroCamara.y - descensoDelHorizonte, transform.position.z);
        transform.localScale = new Vector3(escala, escala, 1f);
    }

    private void OnDestroy()
    {
        Destroy(cielo);
        Destroy(cimaDeLaNube);
    }
}

using UnityEngine;

[RequireComponent(typeof(SpriteRenderer), typeof(BoxCollider2D))]
public sealed class EnemigoDePrueba : MonoBehaviour
{
    [SerializeField, Min(0.1f)] private float velocidad = 1.5f;
    [SerializeField, Range(0f, 1f)] private float alturaEnPantalla = 0.59f;
    [SerializeField] private TerraplenEnMovimiento camino;
    [SerializeField, Min(0f)] private float demoraInicial = 0.2f;
    [SerializeField, Min(0f)] private float demoraEntrePasadas = 1.3f;

    private Camera camara;
    private SpriteRenderer imagen;
    private BoxCollider2D zonaDeImpacto;
    private Bounds bordesDesdeElPivote;
    private float esperaRestante;

    private void Awake()
    {
        camara = Camera.main;
        imagen = GetComponent<SpriteRenderer>();
        zonaDeImpacto = GetComponent<BoxCollider2D>();
        zonaDeImpacto.isTrigger = true;
        bordesDesdeElPivote = imagen.bounds;
        bordesDesdeElPivote.center -= transform.position;
        Ocultar(demoraInicial);
    }

    private void FixedUpdate()
    {
        float semialto = camara.orthographicSize;
        Vector3 centro = camara.transform.position;
        Vector3 posicion = transform.position;

        if (imagen.enabled)
        {
            // El rival continúa su recorrido aunque la cámara del jugador lo deje atrás.
            posicion.x -= velocidad * Time.fixedDeltaTime;
        }
        else
        {
            esperaRestante -= Time.fixedDeltaTime;
            if (esperaRestante > 0f)
                return;

            posicion.x = centro.x + semialto * camara.aspect - bordesDesdeElPivote.min.x;
            imagen.enabled = true;
            zonaDeImpacto.enabled = true;
        }

        float altura = camino != null ? TerraplenEnMovimiento.AlturaEnPantalla : alturaEnPantalla;
        float apoyo = camino != null ? bordesDesdeElPivote.min.y : bordesDesdeElPivote.center.y;
        posicion.y = centro.y + (2f * altura - 1f) * semialto - apoyo;
        transform.position = posicion;
    }

    public bool RecibirImpacto()
    {
        if (!zonaDeImpacto.enabled)
            return false;

        Ocultar(demoraEntrePasadas);
        return true;
    }

    private void Ocultar(float segundos)
    {
        imagen.enabled = false;
        zonaDeImpacto.enabled = false;
        esperaRestante = segundos;
    }
}

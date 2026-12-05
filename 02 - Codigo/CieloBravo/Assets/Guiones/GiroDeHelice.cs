using UnityEngine;

[RequireComponent(typeof(SpriteRenderer))]
public sealed class GiroDeHelice : MonoBehaviour
{
    [SerializeField, Min(0f)] private float vueltasPorSegundo = 2.2f;

    private ControlDeVuelo vuelo;
    private Quaternion orientacionDelEje;
    private float angulo;

    private void Awake()
    {
        vuelo = GetComponentInParent<ControlDeVuelo>();
        orientacionDelEje = transform.localRotation;
    }

    private void Update()
    {
        float giro = 360f * vueltasPorSegundo * vuelo.FactorDeAvance * Time.deltaTime;
        angulo = Mathf.Repeat(angulo + giro, 360f);
        transform.localRotation = orientacionDelEje * Quaternion.AngleAxis(angulo, Vector3.forward);
    }
}

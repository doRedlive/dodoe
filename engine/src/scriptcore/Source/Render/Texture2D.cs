namespace GreenCake;

public class Texture2D : Texture
{
    internal Texture2D(int instanceID, int generation = 1) : base(instanceID, generation) { }

    static Texture2D()
    {
        Object.RegisterType<Texture2D>("Texture2D", (id, gen) => new Texture2D(id, gen));
    }

    public static Texture2D? Load(string path)
    {
        return Resources.Load<Texture2D>(path);
    }
}

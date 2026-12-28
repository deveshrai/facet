pragma Singleton
import QtQuick

QtObject {
    readonly property var all: [
        {
            name: "Tomato soup", sign: "🍅", minutes: 30,
            needs: ["1 kg tomatoes", "1 onion", "2 cloves of garlic", "Basil"],
            steps: ["Chop everything.", "Fry the onion and the garlic.", "Add the tomatoes and let it simmer for 20 minutes.", "Blend it and add the basil."]
        },
        {
            name: "Pancakes", sign: "🥞", minutes: 20,
            needs: ["200 g flour", "2 eggs", "300 ml milk", "A pinch of salt"],
            steps: ["Whisk it all into a batter.", "Let it rest for 10 minutes.", "Bake thin pancakes in a hot pan."]
        },
        {
            name: "Lemon cake", sign: "🍋", minutes: 70,
            needs: ["250 g butter", "250 g sugar", "4 eggs", "250 g flour", "2 lemons"],
            steps: ["Beat the butter and the sugar.", "Add the eggs one by one, then the flour and the peel of the lemons.", "Bake for 50 minutes at 170 °C.", "Pour the juice over the warm cake."]
        }
    ]
}
